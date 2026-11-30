void parse_input(const std::string & input_string,
                            std::vector<int> & degrees,
                            std::vector<int> & genera,
                            std::vector<std::vector<int>> & edges,
                            int & genus,
                            int & root,
                            int & number_threads,
                            int & h0Min,
                            int & h0Max,
                            int & numNodesMin,
                            int & numNodesMax)
{
    
    std::istringstream input(input_string);
    auto read_integer = [&input]() {
        int value;
        if (!(input >> value)){
            throw std::invalid_argument("Expected an integer in the curve description");
        }
        return value;
    };

    const int vertices = read_integer();
    if (vertices <= 0){
        throw std::invalid_argument("Expected at least one vertex");
    }
    for (int i = 0; i < vertices; ++i){
        degrees.push_back(read_integer());
    }
    for (int i = 0; i < vertices; ++i){
        genera.push_back(read_integer());
    }
    const int edge_count = read_integer();
    if (edge_count < 0){
        throw std::invalid_argument("Expected a nonnegative edge count");
    }
    for (int i = 0; i < edge_count; ++i){
        const int from = read_integer();
        const int to = read_integer();
        if (from < 0 || from >= vertices || to < 0 || to >= vertices){
            throw std::invalid_argument("Edge endpoint outside the vertex range");
        }
        edges.push_back({from, to});
    }

    genus = read_integer();
    root = read_integer();
    number_threads = read_integer();
    h0Min = read_integer();
    h0Max = read_integer();
    numNodesMin = read_integer();
    numNodesMax = read_integer();
    input >> std::ws;
    if (!input.eof()){
        throw std::invalid_argument("Unexpected data after the node range");
    }

}


void consistency_check(const int & genus,
                                      const std::vector<int> & genera,
                                      const std::vector<int> & degrees,
                                      const std::vector<std::vector<int>> & edges,
                                      const int & root,
                                      const int & h0Min,
                                      const int & h0Max,
                                      const int & numNodesMin,
                                      const int & numNodesMax,
                                      const int & number_threads)
{
    if (std::any_of(genera.begin(), genera.end(), [](int g){ return g < 0 || g > 1; })){
        throw std::invalid_argument("Component genera must be zero or one");
    }
    if (genus < 0 || root < 2){
        throw std::invalid_argument("Expected nonnegative genus and root order of at least two");
    }
    if (h0Min < 0 || h0Max < h0Min){
        throw std::invalid_argument("Invalid h0 range");
    }
    if (numNodesMin < 0 || numNodesMax < numNodesMin || static_cast<size_t>(numNodesMax) > edges.size()){
        throw std::invalid_argument("Invalid node range");
    }
    if (number_threads < 1 || number_threads > 100){
        throw std::invalid_argument("Thread count must be between 1 and 100");
    }
    if (std::accumulate(degrees.begin(), degrees.end(), 0LL) % root != 0){
        throw std::invalid_argument("Total degree is not divisible by the root order");
    }
}
