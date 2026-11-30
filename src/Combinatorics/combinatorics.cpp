// (1) Compute partitions of an integer N into a sum of n integers with specified minima and maxima.
// (1) Compute partitions of an integer N into a sum of n integers with specified minima and maxima.
// (1) Compute partitions of an integer N into a sum of n integers with specified minima and maxima.

// Task: Given an integer N, partition it into a sum of n integers w_1,...,w_n. The k-th integer w_n can have values minima[k] <= k <= maxima[k].

void comp_partitions(
        const int & N,
        const int & n,
        const std::vector<int> & minima,
        const std::vector<int> & maxima,
        std::vector<std::vector<int>> & partitions){
    
    // Only one value to set?
    if(n == 1) {
        if (minima[0] <= N and N <= maxima[0]){
            partitions.push_back({N});
        }
        return;
    }
    
    // Create stack
    struct SnapShotStruct {
        std::vector<int> p;
    };
    std::stack<SnapShotStruct> snapshotStack;
    
    // Add first snapshot
    SnapShotStruct currentSnapshot;
    currentSnapshot.p = {};
    snapshotStack.push(currentSnapshot);
    
    // Run...
    while(!snapshotStack.empty())
    {
        
        // pick the top snapshot and delete it from the stack
        currentSnapshot= snapshotStack.top();
        snapshotStack.pop();
        
        // current sum
        int current_sum = std::accumulate(currentSnapshot.p.begin(), currentSnapshot.p.end(), 0);

        // position at which we add
        int pos = currentSnapshot.p.size();            
        
        // there are at least two more values to be set
        if (pos < n-1){
        
            // Compute min and max for this placement
            int max = maxima[pos];
            if (N - current_sum < max ){
                max = N - current_sum;
            }
            
            // Iterate over these values
            for (int i = minima[pos]; i <= max; i++){
                std::vector<int> new_partition = currentSnapshot.p;
                new_partition.push_back(i);
                SnapShotStruct newSnapshot;
                newSnapshot.p = new_partition;
                snapshotStack.push(newSnapshot);
            }
            
        }
        
        // only one more value to be set
        else if ((pos == n-1) && (minima[pos] <= N - current_sum) && (N - current_sum <= maxima[pos])){
            std::vector<int> new_partition = currentSnapshot.p;
            new_partition.push_back(N - current_sum);
            partitions.push_back(new_partition);
        }
        
    }
    
}


// (2) Compute number of partitions of an integer f.
// (2) Compute number of partitions of an integer f.
// (2) Compute number of partitions of an integer f.

// Task: Compute the number of partitions of an integer f into n integers w1, ... ,wn with values 1 <= w1, ..., wn < r.
// Careful: THE ORDER DOES MATTER! I.e. 3 = 0 + 1 + 2 is not considered the same as 3 = 2 + 1 + 0!

boost::multiprecision::cpp_int binomial_coefficient(long long n, long long k)
{
    k = std::min(k, n - k);
    boost::multiprecision::cpp_int result = 1;
    for (long long i = 1; i <= k; ++i){
        result *= n - k + i;
        result /= i;
    }
    return result;
}

boost::multiprecision::int128_t number_partitions(long long f, int n, int r)
{
    const long long maximum = static_cast<long long>(n) * (r - 1);
    if (n <= 0 || f < n || f > maximum){return 0;}
    if (n == 1){return 1;}
    // Subtract one per edge. Reflecting every weight exchanges the two
    // endpoints, so either distance from the allowed extremes gives the count.
    const long long excess = std::min(f - n, maximum - f);
    if (n == 2){return excess + 1;}

    // Coefficient of x^excess in (1-x^(r-1))^n / (1-x)^n.
    // The alternating terms can exceed the final count, even when it fits.
    boost::multiprecision::cpp_int count = 0, choose_groups = 1;
    const long long terms = std::min<long long>(n, excess / (r - 1));
    for (long long j = 0; j <= terms; ++j){
        const auto placements = binomial_coefficient(excess - j * (r - 1) + n - 1, n - 1);
        if (j % 2 == 0){count += choose_groups * placements;}
        else {count -= choose_groups * placements;}
        choose_groups *= n - j;
        choose_groups /= j + 1;
    }
    return static_cast<boost::multiprecision::int128_t>(count);
}
