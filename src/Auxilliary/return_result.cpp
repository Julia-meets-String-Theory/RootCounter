#include <filesystem>

void return_result(const std::string & full_path,
                            const std::vector<std::vector<boost::multiprecision::int128_t>> & n_exact,
                            const std::vector<std::vector<boost::multiprecision::int128_t>> & n_lower_bound,
                            const int & numberBlowupsConsidered,
                            const int & numNodesMin,
                            const int & genus,
                            const int & root,
                            const int & h0Min,
                            const int & h0Max,
                            const int & b1,
                            const std::chrono::steady_clock::time_point & before,
                            const std::chrono::steady_clock::time_point & after,
                            const std::vector<std::vector<std::vector<int>>> & unsorted)
{
    
    // Write reports beside the invoked executable. A bare name uses the current directory.
    const auto dir_path = std::filesystem::path(full_path).parent_path();
    
    // (2) Save the computed numbers of to a result file.
    std::ofstream file1;
    file1.exceptions(std::ios::failbit | std::ios::badbit);
    file1.open(dir_path / "result.txt");
    print_vector_of_vector_to_file(file1, "[[", n_exact);
    print_vector_of_vector_to_file(file1, "],\n[", n_lower_bound);
    file1 << "]];";
    file1.close();
    
    // (3) Save the unsorted setups to another file and print them to the console.
    std::ofstream file2;
    file2.exceptions(std::ios::failbit | std::ios::badbit);
    file2.open(dir_path / "unsorted_setups.txt");
    for (int i = 0; i < unsorted.size(); i++){
        // extract edges
        std::vector<std::vector<int>> nodal_edges_of_setup(unsorted[i].begin()+3, unsorted[i].end());
        
        // print to the console
        std::cout << "##################\n";
        print_vector_of_vector("Edges:\n", nodal_edges_of_setup);
        print_vector("Genera: ", unsorted[i][0]);
        print_vector("Degrees: ", unsorted[i][1]);
        std::cout << "Lower bound on h0: " << std::to_string(unsorted[i][2][0]) << "\n";
        std::cout << "##################\n\n";
        
        // print to file
        file2 << "##################\n";
        print_vector_of_vector_to_file(file2, "Edges", nodal_edges_of_setup);
        print_vector_to_file(file2, "Genera ", unsorted[i][0]);
        print_vector_to_file(file2, "Degrees ", unsorted[i][1]);
        file2 << "Lower bound on h0: " << std::to_string(unsorted[i][2][0]) << "\n";
        file2 << "##################\n\n";
    }
    file2.close();
    
    // (4) By theory, we expect a certain number of root bundles. Compute that number and the number of root bundles we actually found.
    const boost::multiprecision::cpp_int geo_mult = pow(boost::multiprecision::cpp_int(root), b1);
    const boost::multiprecision::cpp_int expected = pow(boost::multiprecision::cpp_int(root), 2u * genus);
    const boost::multiprecision::cpp_int total_number_roots = expected / geo_mult;
    boost::multiprecision::int128_t total_roots_found = sum(n_exact) + sum(n_lower_bound);
    
    // (5) Print the numbers we found.
    std::cout << "\n";
    for (int j = 0; j <= numberBlowupsConsidered; j++){
        std::cout << j + numNodesMin << ":\t";
        for (int i = 0; i <= h0Max - h0Min; i++){
            std::cout << n_exact[i][j] << "\t" << n_lower_bound[i][j] << "\t";
        }
        std::cout << "\n";
    }
    std::cout << "Total:\t";
    for (int i = 0; i <= h0Max - h0Min; i++){
        std::cout << sum(n_exact[i]) << "\t" << sum(n_lower_bound[i]) << "\t";
    }
    std::cout << "\n\n";
    
    // (6) Print the percentages we found.
    using LongFloat=boost::multiprecision::cpp_bin_float_quad;
    for (int j = 0; j <= numberBlowupsConsidered; j++){
        std::cout << j + numNodesMin << ":\t";
        for (int i = 0; i <= h0Max - h0Min; i++){
            std::cout << std::setprecision(3) << LongFloat(100) * LongFloat(n_exact[i][j]) / LongFloat(total_number_roots) << "\t";
            std::cout << std::setprecision(3) << LongFloat(100) * LongFloat(n_lower_bound[i][j]) / LongFloat(total_number_roots) << "\t";
        }
        std::cout << "\n";
    }
    std::cout << "Total:\t";
    for (int i = 0; i <= h0Max - h0Min; i++){
        std::cout << std::setprecision(3) << LongFloat(100) * LongFloat(sum(n_exact[i])) / LongFloat(total_number_roots) << "\t";
        std::cout << std::setprecision(3) << LongFloat(100) * LongFloat(sum(n_lower_bound[i])) / LongFloat(total_number_roots) << "\t";
    }
    std::cout << "\n\n";
    
    // (7) Print summary
    std::cout << "\n##########################################\n";
    std::cout << "Results:\n";
    std::cout << "-----------------------\n";
    std::cout << "Number of roots found: " << (geo_mult * total_roots_found) << "\n";
    std::cout << "Number of roots expected: " << expected << "\n";
    std::cout << "Difference: " << expected - (geo_mult * total_roots_found) << "\n";
    std::cout << "Time for run: " << std::chrono::duration_cast<std::chrono::seconds>(after - before).count() << "[s]\n";
    std::cout << "##########################################\n\n";
    
    // (8) Print numbers in a format that can be directly pasted into LaTeX
    bool LaTeX = true;
    std::cout << "\n\n";
    std::cout << "###################\n";
    std::cout << "LATEX Code:\n";
    std::cout << "###################\n";
    std::cout << "\n";
    if (LaTeX){
        
        // 8.1 Print the absolute numbers in LaTeX table
        std::cout << "\\begin{tabular}{c|";
        for (int i = 0; i < h0Max - h0Min; i++){
            std::cout << "cc|";
        }
        std::cout << "cc}\n";
        std::cout << "\\toprule\n";
        std::cout << "N & ";
        for (int i = 0; i < h0Max - h0Min; i++){
            std::cout << "$h^0 = " << h0Min + i << "$ & $h^0 \\geq " << h0Min + i << "$ & ";
        }
        std::cout << "$h^0 = " << h0Max << "$ & $h^0 \\geq " << h0Max << "$ \\\\\n";
        std::cout << "\\midrule\n";
        for (int j = 0; j <= numberBlowupsConsidered; j++){
            std::cout << j + numNodesMin << " & ";
            for (int i = 0; i < h0Max - h0Min; i++){
                std::cout << n_exact[i][j] << " & " << n_lower_bound[i][j] << " & ";
            }
            std::cout << n_exact[h0Max - h0Min][j] << " & " << n_lower_bound[h0Max - h0Min][j] << " \\\\\n";
        }
        std::cout << "\\midrule\n";
        std::cout << "\\Sigma & ";
        for (int i = 0; i < h0Max - h0Min; i++){
            std::cout << sum(n_exact[i]) << " & " << sum(n_lower_bound[i]) << " & ";
        }
        std::cout << sum(n_exact[h0Max - h0Min]) << " & " << sum(n_lower_bound[h0Max - h0Min]) << " \\\\\n";
        std::cout << "\\bottomrule\n";
        std::cout << "\\end{tabular}\n";
        
        std::cout << "\n\n";
        
        // 8.2 Print the percentages in LaTeX table
        std::cout << "\\begin{tabular}{c|";
        for (int i = 0; i < h0Max - h0Min; i++){
            std::cout << "cc|";
        }
        std::cout << "cc}\n";
        std::cout << "\\toprule\n";
        std::cout << "N & ";
        for (int i = 0; i < h0Max - h0Min; i++){
            std::cout << "$h^0 = " << h0Min + i << "$ & $h^0 \\geq " << h0Min + i << "$ & ";
        }
        std::cout << "$h^0 = " << h0Max << "$ & $h^0 \\geq " << h0Max << "$ \\\\\n";
        std::cout << "\\midrule\n";
        for (int j = 0; j <= numberBlowupsConsidered; j++){
            std::cout << j + numNodesMin << " & ";
            for (int i = 0; i < h0Max - h0Min; i++){
                std::cout << std::setprecision(3) << LongFloat(100) * LongFloat(n_exact[i][j]) / LongFloat(total_number_roots) << " & ";
                std::cout << std::setprecision(3) << LongFloat(100) * LongFloat(n_lower_bound[i][j]) / LongFloat(total_number_roots) << " & ";
            }
            std::cout << std::setprecision(3) << LongFloat(100) * LongFloat(n_exact[h0Max - h0Min][j]) / LongFloat(total_number_roots) << " & ";
            std::cout << std::setprecision(3) << LongFloat(100) * LongFloat(n_lower_bound[h0Max - h0Min][j]) / LongFloat(total_number_roots) << " \\\\\n";
        }
        std::cout << "\\midrule\n";
        std::cout << "$\\Sigma$ & ";
        for (int i = 0; i < h0Max - h0Min; i++){
            std::cout << std::setprecision(3) << LongFloat(100) * LongFloat(sum(n_exact[i])) / LongFloat(total_number_roots) << " & ";
            std::cout << std::setprecision(3) << LongFloat(100) * LongFloat(sum(n_lower_bound[i])) / LongFloat(total_number_roots) << " & ";
        }
        std::cout << std::setprecision(3) << LongFloat(100) * LongFloat(sum(n_exact[h0Max - h0Min])) / LongFloat(total_number_roots) << " & ";
        std::cout << std::setprecision(3) << LongFloat(100) * LongFloat(sum(n_lower_bound[h0Max - h0Min])) / LongFloat(total_number_roots) << " \\\\\n";
        std::cout << "\\bottomrule\n";
        std::cout << "\\end{tabular}\n";
    }
    
}
