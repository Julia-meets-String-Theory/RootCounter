void compute_root_bundles(const std::vector<std::vector<int>> &edges,
                          const std::vector<int> &degrees, const std::vector<int> &genera,
                          int root, int h0_min, int h0_max, const std::vector<char> &nodal,
                          std::vector<SectionCount> &counts,
                          std::vector<std::vector<std::vector<int>>> &unsorted_setups)
{
    std::vector<std::vector<int>> nodal_edges, resolved_edges;
    std::vector<long long> adjusted_degrees(degrees.begin(), degrees.end());
    boost::multiprecision::int128_t loop_multiplicity = 1;
    std::vector<int> valence(degrees.size());
    for (size_t i = 0; i < edges.size(); ++i){
        const auto &edge = edges[i];
        if (nodal[i]){
            nodal_edges.push_back(edge);
        } else if (edge[0] == edge[1]){
            adjusted_degrees[edge[0]] -= root;
            loop_multiplicity *= root - 1;
        } else {
            resolved_edges.push_back(edge);
            ++valence[edge[0]];
            ++valence[edge[1]];
        }
    }
    // Preserve the ordering used by the detailed unsorted-setup report.
    std::reverse(nodal_edges.begin(), nodal_edges.end());
    count_fluxes(adjusted_degrees, genera, nodal_edges, root, valence, resolved_edges,
                 h0_min, h0_max, loop_multiplicity, counts, unsorted_setups);
}

// Process each partial blowup once for the whole requested h0 interval.
// The cursor streams node subsets; only the workers' current masks are stored.
std::vector<SectionCount> count_node_subsets(const std::vector<std::vector<int>> &edges,
                    const std::vector<int> &degrees, const std::vector<int> &genera,
                    int root, int h0_min, int h0_max, int nodes, int threads,
                    std::vector<std::vector<std::vector<int>>> &unsorted_setups)
{
    std::vector<char> next(edges.size());
    std::fill_n(next.begin(), nodes, 1);
    const size_t rows = static_cast<size_t>(h0_max - h0_min) + 1;
    std::vector<SectionCount> counts(rows);
    if (nodes == 0 || nodes == edges.size()){
        compute_root_bundles(edges, degrees, genera, root, h0_min, h0_max, next, counts, unsorted_setups);
        return counts;
    }

    bool available = true;
    std::mutex cursor_mutex;
    auto run = [&](std::vector<SectionCount> &local){
        std::vector<char> nodal;
        for (;;){
            {
                std::lock_guard<std::mutex> lock(cursor_mutex);
                if (!available){return;}
                nodal = next;
                available = std::prev_permutation(next.begin(), next.end());
            }
            compute_root_bundles(edges, degrees, genera, root, h0_min, h0_max, nodal, local, unsorted_setups);
        }
    };
    // Cap the pool at the number of available combinations.
    size_t workers = 1;
    for (int i = 1; i <= std::min<size_t>(nodes, edges.size() - nodes) && workers < threads; ++i){
        workers = std::min<size_t>(threads, workers * (edges.size() - i + 1) / i);
    }
    std::vector<std::vector<SectionCount>> partial(workers - 1, std::vector<SectionCount>(rows));
    boost::thread_group pool;
    for (auto &local : partial){
        pool.create_thread([&run, &local]{run(local);});
    }
    run(counts);
    pool.join_all();
    for (const auto &local : partial){
        for (size_t row = 0; row < rows; ++row){
            counts[row].exact += local[row].exact;
            counts[row].lower += local[row].lower;
        }
    }
    return counts;
}

void count_roots(const std::string input,
                 const std::string & full_path,
                 const bool & details,
                 std::vector<std::vector<boost::multiprecision::int128_t>> & n_exact,
                 std::vector<std::vector<boost::multiprecision::int128_t>> & n_lower_bound,
                 std::vector<std::vector<std::vector<int>>> & unsorted_setups)
{

    // (1) Parse input
    std::vector<int> degrees, genera;
    std::vector<std::vector<int>> edges;
    int genus, root, number_threads, h0Min, h0Max, numNodesMin, numNodesMax;
    parse_input(input, degrees, genera, edges, genus, root, number_threads, h0Min, h0Max, numNodesMin, numNodesMax);

    // (2) Consistency check
    consistency_check(genus, genera, degrees, edges, root, h0Min, h0Max, numNodesMin, numNodesMax, number_threads);

    // (3) Count root bundles
    std::chrono::steady_clock::time_point before = std::chrono::steady_clock::now();
    const auto lower_bound = std::accumulate(degrees.begin(), degrees.end(), 0LL) / root - genus + 1;
    const size_t rows = static_cast<size_t>(h0Max - h0Min) + 1;
    const size_t cols = static_cast<size_t>(numNodesMax - numNodesMin) + 1;
    const size_t exact_offset = n_exact.size(), lower_offset = n_lower_bound.size();
    n_exact.insert(n_exact.end(), rows, std::vector<boost::multiprecision::int128_t>(cols));
    n_lower_bound.insert(n_lower_bound.end(), rows, std::vector<boost::multiprecision::int128_t>(cols));
    if (lower_bound <= h0Max){
        const int first_h0 = std::max<long long>(h0Min, lower_bound);
        for (int nodes = numNodesMin; nodes <= numNodesMax; ++nodes){
            const auto counts = count_node_subsets(edges, degrees, genera, root, first_h0, h0Max,
                                                   nodes, number_threads, unsorted_setups);
            for (size_t i = 0; i < counts.size(); ++i){
                const size_t row = i + (first_h0 - h0Min);
                n_exact[exact_offset + row][nodes - numNodesMin] = counts[i].exact;
                n_lower_bound[lower_offset + row][nodes - numNodesMin] = counts[i].lower;
            }
        }
    }
    std::chrono::steady_clock::time_point after = std::chrono::steady_clock::now();

    // (3) Return the result
    if (details){
        return_result(full_path, n_exact, n_lower_bound, numNodesMax - numNodesMin, numNodesMin, genus, root, h0Min, h0Max, betti_number(edges), before, after, unsorted_setups);
    }

}

void count_roots(const std::string input,
                 std::vector<std::vector<boost::multiprecision::int128_t>> & n_exact,
                 std::vector<std::vector<boost::multiprecision::int128_t>> & n_lower_bound)
{
    std::vector<std::vector<std::vector<int>>> unsorted_setups;
    count_roots(input, "", false, n_exact, n_lower_bound, unsorted_setups);
}
