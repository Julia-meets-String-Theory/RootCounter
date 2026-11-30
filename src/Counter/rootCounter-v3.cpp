// Parallel edges may be assigned together: once their total weight at one
// endpoint is fixed, the opposite endpoint receives count * root - weight.
struct WeightGroup {
    int from, to, count;
    int remaining_from, remaining_to;
};

std::vector<WeightGroup> weight_groups(const std::vector<std::vector<int>> &edges,
                                       const std::vector<int> &valence)
{
    std::vector<std::map<int, int>> neighbors(valence.size());
    for (const auto &edge : edges){
        ++neighbors[edge[0]][edge[1]];
        ++neighbors[edge[1]][edge[0]];
    }
    std::vector<WeightGroup> groups;
    std::vector<int> remaining = valence;
    while (true){
        // The last neighbor of a vertex has a forced weight. Visiting
        // low-degree vertices first exposes those constraints early.
        size_t from = neighbors.size();
        for (size_t v = 0; v < neighbors.size(); ++v){
            if (!neighbors[v].empty() &&
                (from == neighbors.size() || neighbors[v].size() < neighbors[from].size())){
                from = v;
            }
        }
        if (from == neighbors.size()){break;}
        for (const auto &[to, count] : neighbors[from]){
            remaining[from] -= count;
            remaining[to] -= count;
            groups.push_back({static_cast<int>(from), to, count, remaining[from], remaining[to]});
            neighbors[to].erase(from);
        }
        neighbors[from].clear();
    }
    return groups;
}

// A suffix count depends only on the fluxes still required at its endpoints.
// Use a dense mixed-radix table where this state space is small. Each partial
// blowup has its own tables, shared across all of its degree distributions.
struct FluxDigit {
    size_t vertex;
    long long minimum, step, width;
};

struct SuffixCounts {
    std::vector<FluxDigit> digits;
    std::vector<boost::multiprecision::int128_t> values;

    size_t index(const std::vector<long long> &flux) const {
        size_t key = 0;
        for (const auto &d : digits){
            key = key * d.width + (flux[d.vertex] - d.minimum) / d.step;
        }
        return key;
    }
};

std::vector<SuffixCounts> suffix_tables(const std::vector<WeightGroup> &groups,
                                        const std::vector<int> &valence,
                                        const std::vector<long long> &first, int root)
{
    std::vector<SuffixCounts> tables(groups.size());
    std::vector<int> remaining(valence.size());
    // Bound the total cache per worker, regardless of curve size or root order.
    size_t budget = 8192;
    for (size_t i = groups.size(); i-- > 0;){
        const auto &g = groups[i];
        remaining[g.from] += g.count;
        remaining[g.to] += g.count;
        if (!budget || i == 0 || i + 1 == groups.size() || groups[i-1].from == g.from){
            continue;
        }
        std::vector<FluxDigit> digits;
        for (size_t v = 0; v < valence.size(); ++v){
            if (remaining[v] == 0){continue;}
            const bool untouched = remaining[v] == valence[v];
            const long long low = untouched ? first[v] : remaining[v];
            const long long step = untouched ? root : 1;
            const long long high = static_cast<long long>(remaining[v]) * (root - 1);
            const long long width = (high - low) / step + 1;
            if (width > 1){digits.push_back({v, low, step, width});}
        }
        // The total remaining flux is fixed by the suffix edges, so the
        // widest coordinate can be recovered from the others.
        if (!digits.empty()){
            digits.erase(std::max_element(digits.begin(), digits.end(),
                [](const auto &a, const auto &b){return a.width < b.width;}));
        }
        size_t entries = 1;
        for (const auto &d : digits){
            if (d.width > static_cast<long long>(budget / entries)){
                entries = 0;
                break;
            }
            entries *= d.width;
        }
        if (entries){
            tables[i].digits = std::move(digits);
            tables[i].values.assign(entries, -1);
            budget -= entries;
        }
    }
    return tables;
}

boost::multiprecision::int128_t assignment_count(const std::vector<WeightGroup> &groups,
                                                  std::vector<SuffixCounts> &tables, size_t next,
                                                  int root, std::vector<long long> &flux)
{
    if (next == groups.size()){
        return 1;
    }
    auto &table = tables[next];
    size_t key = 0;
    if (!table.values.empty()){
        key = table.index(flux);
        if (table.values[key] >= 0){return table.values[key];}
    }
    const auto &g = groups[next];
    const long long max_weight = root - 1;
    const long long pair_total = 1LL * g.count * root;
    const long long from = flux[g.from], to = flux[g.to];

    // Every remaining half-edge needs a weight in [1, root-1]. Intersect
    // both endpoints' constraints before considering any assignments.
    const long long first = std::max({static_cast<long long>(g.count),
        from - g.remaining_from * max_weight, pair_total - to + g.remaining_to});
    const long long last = std::min({g.count * max_weight,
        from - g.remaining_from, pair_total - to + g.remaining_to * max_weight});

    boost::multiprecision::int128_t total = 0;
    for (long long w = first; w <= last; ++w){
        flux[g.from] = from - w;
        flux[g.to] = to - (pair_total - w);
        const auto suffix = assignment_count(groups, tables, next + 1, root, flux);
        if (g.count == 1){
            total += suffix;
        } else {
            total += suffix * number_partitions(w, g.count, root);
        }
    }
    flux[g.from] = from;
    flux[g.to] = to;
    if (!table.values.empty()){table.values[key] = total;}
    return total;
}

struct SectionCount {
    boost::multiprecision::int128_t exact = 0;
    boost::multiprecision::int128_t lower = 0;
};

void record_flux(const std::vector<int> &normalized_degrees,
                 const std::vector<int> &genera, const std::vector<std::vector<int>> &nodal_edges,
                 bool lower_bound, const boost::multiprecision::int128_t &multiplicity,
                 int number_elliptic_curves, const boost::multiprecision::int128_t &roots_per_elliptic,
                 const boost::multiprecision::int128_t &number_local_roots, SectionCount &counts,
                 std::vector<std::vector<std::vector<int>>> &unsorted_setups)
{
    if (!lower_bound){
        counts.exact += multiplicity * number_local_roots;
        return;
    }

    // Distinguish isolated elliptic ambiguity while collecting unresolved setups.
    bool only_isolated_elliptic_curves_cause_trouble = true;
    int ambiguous_isolated_elliptics = 0;
    std::vector<std::vector<std::vector<int>>> edges_of_cc;
    std::vector<std::vector<int>> degs_of_cc, gens_of_cc;
    find_connected_components(nodal_edges, normalized_degrees, genera, edges_of_cc, degs_of_cc, gens_of_cc);
    for (int j = 0; j < edges_of_cc.size(); j++){
        bool lower_bound_for_cc;
        h0_on_nodal_curve(degs_of_cc[j], edges_of_cc[j], gens_of_cc[j], lower_bound_for_cc);
        if (lower_bound_for_cc){

            // A single vertex can still carry nodal self-loops.
            if (!edges_of_cc[j].empty()){
                only_isolated_elliptic_curves_cause_trouble = false;
            } else {
                ++ambiguous_isolated_elliptics;
            }

            // Standardize the graph
            std::vector<int> new_degrees, new_genera;
            std::vector<std::vector<int>> new_edges;
            standardize(degs_of_cc[j], edges_of_cc[j], gens_of_cc[j], new_degrees, new_edges, new_genera);

            // Identify the connected components
            std::vector<std::vector<std::vector<int>>> standardized_edges_of_cc;
            std::vector<std::vector<int>> standardized_degs_of_cc, standardized_gens_of_cc;
            find_connected_components(new_edges, new_degrees, new_genera, standardized_edges_of_cc, standardized_degs_of_cc, standardized_gens_of_cc);

            // Iterate over the standardized connected components
            for (int k = 0; k < standardized_edges_of_cc.size(); k++){
                bool lower_bound_test = false;
                int sections = h0_on_standardized_connected_nodal_curve(standardized_degs_of_cc[k], standardized_edges_of_cc[k], standardized_gens_of_cc[k], lower_bound_test);
                if (lower_bound_test){
                    std::vector<std::vector<int>> new_unsorted_setup = {standardized_gens_of_cc[k], standardized_degs_of_cc[k], {sections}};
                    for (int l = 0; l < standardized_edges_of_cc[k].size(); l++){
                        new_unsorted_setup.push_back(standardized_edges_of_cc[k][l]);
                    }
                    UpdateUnsortedThreadSafe(unsorted_setups, new_unsorted_setup);
                }
            }

        }
    }

    // If the only issue with computing h0 on this nodal curve are isolated g = 1 curves, then we can provide a more precise update on our root counters.
    if (only_isolated_elliptic_curves_cause_trouble){
        boost::multiprecision::int128_t precise = 1;
        for (int j = 0; j < number_elliptic_curves; ++j){
            precise *= j < ambiguous_isolated_elliptics ? roots_per_elliptic - 1 : roots_per_elliptic;
        }
        counts.exact += multiplicity * precise;
        counts.lower += multiplicity * (number_local_roots - precise);
    }
    else{
        counts.lower += multiplicity * number_local_roots;
    }
}

// Enumerate only vertex fluxes which give integral root degrees. Their sum
// is fixed because the two weights on each resolved edge add up to root.
void count_fluxes(const std::vector<long long> &degrees, const std::vector<int> &genera,
                  const std::vector<std::vector<int>> &nodal_edges, int root,
                  const std::vector<int> &valence, const std::vector<std::vector<int>> &resolved_edges,
                  int h0_min, int h0_max, const boost::multiprecision::int128_t &loop_multiplicity,
                  std::vector<SectionCount> &counts,
                  std::vector<std::vector<std::vector<int>>> &unsorted_setups)
{
    const size_t n = degrees.size();
    std::vector<long long> first(n), capacity(n);
    std::vector<int> root_degrees(n);
    std::vector<size_t> variable;
    long long needed = static_cast<long long>(resolved_edges.size()) * root;
    long long max_sections = 0;
    for (size_t v = 0; v < n; ++v){
        const long long low = valence[v], high = low * (root - 1);
        const long long residue = (degrees[v] - low) % root;
        first[v] = low + (residue < 0 ? residue + root : residue);
        if (first[v] > high){return;}
        root_degrees[v] = (degrees[v] - first[v]) / root;
        max_sections += std::max(0LL, static_cast<long long>(root_degrees[v]) + 1);
        needed -= first[v];
        // Admissible fluxes differ by root, or one unit of root degree.
        capacity[v] = (high - first[v]) / root;
        if (capacity[v] > 0){variable.push_back(v);}
    }
    if (max_sections < h0_min || needed < 0 || needed % root != 0){return;}
    std::vector<long long> suffix_capacity(variable.size() + 1);
    for (size_t j = variable.size(); j-- > 0;){
        suffix_capacity[j] = capacity[variable[j]] + suffix_capacity[j+1];
    }
    if (needed / root > suffix_capacity.front()){return;}

    const int elliptics = std::count(genera.begin(), genera.end(), 1);
    const boost::multiprecision::int128_t roots_per_elliptic = boost::multiprecision::int128_t(root) * root;
    const boost::multiprecision::int128_t local_roots = boost::multiprecision::pow(roots_per_elliptic, elliptics);

    const auto groups = weight_groups(resolved_edges, valence);
    auto tables = suffix_tables(groups, valence, first, root);
    auto flux = first;
    auto visit = [&](auto &self, size_t j, long long units) -> void {
        if (j == variable.size()){
            bool lower_bound;
            int h0 = h0_on_nodal_curve(root_degrees, nodal_edges, genera, lower_bound);
            if (h0 < h0_min || h0 > h0_max){
                return;
            }
            const auto ways = assignment_count(groups, tables, 0, root, flux);
            if (ways != 0){
                record_flux(root_degrees, genera, nodal_edges, lower_bound, ways * loop_multiplicity,
                            elliptics, roots_per_elliptic, local_roots, counts[h0 - h0_min], unsorted_setups);
            }
            return;
        }
        const size_t v = variable[j];
        const long long low = std::max(0LL, units - suffix_capacity[j+1]);
        const long long high = std::min(capacity[v], units);
        const long long initial_degree = (degrees[v] - first[v]) / root;
        for (long long extra = low; extra <= high; ++extra){
            flux[v] = first[v] + extra * root;
            root_degrees[v] = initial_degree - extra;
            self(self, j + 1, units - extra);
        }
    };
    visit(visit, 0, needed / root);
}
