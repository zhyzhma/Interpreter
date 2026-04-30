#include <lib/interpreter.h>
#include <gtest/gtest.h>

TEST(AlgorithmSuite, DijkstraTest) {
    std::string code = R"(
        dijkstra = function(adj_list) 
            visited = [false] * len(adj_list)
            dist = [inf] * len(adj_list)
            dist[0] = 0
            for a in range(len(adj_list))
                min_vert = -1
                min_dist = inf
                for i in range(len(adj_list))
                    if not visited[i] and dist[i] < min_dist then
                        min_vert = i
                    end if
                end for
                if min_vert == -1 then
                    return dist
                end if
                visited[min_vert] = true
                for edge in adj_list[min_vert]
                    if dist[edge[0]] > dist[min_vert] + edge[1] then
                        dist[edge[0]] = dist[min_vert] + edge[1]
                    end if
                end for
            end for
            return dist
        end function
        
        list = [
        [[1, 7], [2, 9], [5, 14]], // 0
        [[2, 10], [3, 15]], // 1
        [[3, 11], [5, 2]], // 2
        [[4, 6]], // 3
        [[5, 9]], // 4
        [] // 5
        ]

        result = dijkstra(list)
        print(result)
    )";
    std::istringstream input(code);
    std::ostringstream output;

    ASSERT_TRUE(interpret(input, output));
    ASSERT_EQ(output.str(), "[0, 7, 9, 20, 26, 11]");
}