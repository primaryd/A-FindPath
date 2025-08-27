#include <random>
#include <algorithm>
#include "main.cpp"

// 测试数据构造器类
class TestDataGenerator {
private:
    int grid_size;
    std::mt19937 gen;

public:
    TestDataGenerator(int grid_size, int seed = 42) : grid_size(grid_size), gen(seed) {}

    // 生成随机位置
    Position generate_random_position() {
        std::uniform_int_distribution<> dis(0, grid_size - 1);
        return std::make_tuple(dis(gen), dis(gen));
    }

    // 生成不重复的起点-终点对
    std::vector<StartAndEnd> generate_path_pairs(int num_pairs) {
        std::vector<StartAndEnd> pairs;
        std::set<Position> used_positions;

        while (pairs.size() < num_pairs) {
            Position start = generate_random_position();
            Position end = generate_random_position();

            // 确保起点和终点不同，且不在已使用位置中
            if (start != end &&
                used_positions.find(start) == used_positions.end() &&
                used_positions.find(end) == used_positions.end()) {

                pairs.emplace_back(start, end);
                used_positions.insert(start);
                used_positions.insert(end);
            }
        }
        return pairs;
    }

    // 生成随机障碍物
    Path generate_obstacles(int num_obstacles, const std::set<Position>& excluded_positions = {}) {
        Path obstacles;
        std::set<Position> used_positions = excluded_positions;

        while (obstacles.size() < num_obstacles) {
            Position obstacle = generate_random_position();

            if (used_positions.find(obstacle) == used_positions.end()) {
                obstacles.push_back(obstacle);
                used_positions.insert(obstacle);
            }
        }
        return obstacles;
    }

    // 生成边界障碍物（创建迷宫效果）
    Path generate_border_obstacles(int density = 15) {  // 降低密度
        Path obstacles;
        std::uniform_int_distribution<> dis(1, 100);

        for (int i = 0; i < grid_size; i++) {
            for (int j = 0; j < grid_size; j++) {
                bool is_border = (i == 0 || i == grid_size - 1 || j == 0 || j == grid_size - 1);
                bool is_random = dis(gen) <= density;

                // 允许边界有“门”，内部稀疏
                if (is_border) {
                    // 边界每 5 格留一个空位（形成“门”）
                    if ((i == 0 || i == grid_size - 1) && j % 5 == 0) continue; // 水平边界留门
                    if ((j == 0 || j == grid_size - 1) && i % 5 == 0) continue; // 垂直边界留门
                    obstacles.emplace_back(i, j);
                }
                else if (is_random) {
                    obstacles.emplace_back(i, j);
                }
            }
        }
        return obstacles;
    }

        
    void generate_test_scenario(GridPlane& grid, int num_agents, int num_obstacles, int scenario_type = 0) {
        
        std::cout << "=== 生成测试场景 ===" << std::endl;
        std::cout << "网格大小: " << grid_size << "x" << grid_size << std::endl;
        std::cout << "起点终点数量: " << num_agents << std::endl;
        std::cout << "障碍物数量: " << num_obstacles << std::endl;

        // 生成起点-终点对
        auto path_pairs = generate_path_pairs(num_agents);

        std::set<Position> excluded_positions;
        for (const auto& pair : path_pairs) {
            excluded_positions.insert(pair.start);
            excluded_positions.insert(pair.end);
        }

        Path obstacles;
        if (scenario_type == 0) {
            // 普遍情况：随机障碍
            obstacles = generate_obstacles(num_obstacles, excluded_positions);
        }
        else if (scenario_type == 1) {
            // 极端情况1：高密度随机障碍（但不封死）
            obstacles = generate_obstacles(num_obstacles * 2, excluded_positions);  // 只比正常多一点
        }
        else if (scenario_type == 2) {
            // 极端情况2：迷宫式障碍（可控）
            obstacles = generate_border_obstacles(10);  // 低密度 + 有门
        }

        grid.add_Obstract(obstacles);

        // 打印测试信息
        std::cout << "起点-终点对:" << std::endl;
        for (size_t i = 0; i < path_pairs.size(); i++) {
            auto [sx, sy] = path_pairs[i].start;
            auto [ex, ey] = path_pairs[i].end;
            std::cout << "  起点终点 " << i + 1 << ": (" << sx << "," << sy << ") -> (" << ex << "," << ey << ")" << std::endl;
        }

        std::cout << "障碍物位置:" << std::endl;
        for (size_t i = 0; i < std::min(10, (int)obstacles.size()); i++) {
            auto [x, y] = obstacles[i];
            std::cout << "  (" << x << "," << y << ")";
            if ((i + 1) % 5 == 0) std::cout << std::endl;
        }
        if (obstacles.size() > 10) std::cout << "  ... 等" << obstacles.size() << "个障碍物";
        std::cout << std::endl << std::endl;

        // 运行测试
      
        std::cout << "使用BFS算法查找路径:" << std::endl;
        grid.find_All_Path(path_pairs, 0);

        std::cout << "\n使用A_star算法查找路径:" << std::endl;
        grid.find_All_Path(path_pairs, 1);
       
        std::cout << "\n使用A_star(优化)算法查找路径:" << std::endl;
        grid.find_All_Path(path_pairs, 2);
    }
};

// 修改后的main函数
// 
// 
// 
// 

std::string filename;

int main() {
    // 只设置一次随机种子
    std::srand(static_cast<unsigned int>(std::time(nullptr)));

    const int TOTAL_NORMAL = 500;
    const int TOTAL_EXTREME = 200;
    const int TOTAL = TOTAL_NORMAL + TOTAL_EXTREME;

    std::cout << "开始生成 " << TOTAL << " 组测试数据...\n";

    for (int i = 0; i < TOTAL; ++i) {
        int GRID_SIZE;
        int NUM_AGENTS;
        int NUM_OBSTACLES;

        if (i < TOTAL_NORMAL) {
            // 🟢 普遍情况：中等规模，合理密度
            GRID_SIZE = 10 + rand() % 90;  // 10 ~ 99
            NUM_AGENTS = GRID_SIZE * (0.2 + static_cast<double>(rand()) / RAND_MAX * 0.3); // 20%~50%
            NUM_OBSTACLES = GRID_SIZE * (0.1 + static_cast<double>(rand()) / RAND_MAX * 0.2) + 4; // 10%~30% + 偏移
            std::cout << "[" << i + 1 << "/" << TOTAL << "] 普遍情况: " << GRID_SIZE << "x" << GRID_SIZE;
        }
        else {
            // 极端情况：三种子类型随机选择
            int type = rand() % 3;
            switch (type) {
            case 0: // 超大网格
                GRID_SIZE = 100 + rand() % 200; // 100 ~ 299
                break;
            case 1: // 高障碍密度
                GRID_SIZE = 30 + rand() % 70; // 30 ~ 69
                break;
            case 2: // 高智能体密度
                GRID_SIZE = 20 + rand() % 80; // 20 ~ 69
                break;
            }
            NUM_AGENTS = (type == 2)
                ? GRID_SIZE * (0.6 + static_cast<double>(rand()) / RAND_MAX * 0.3) // 60%~90%
                : GRID_SIZE * (0.3 + static_cast<double>(rand()) / RAND_MAX * 0.2); // 30%~50%

            NUM_OBSTACLES = (type == 1)
                ? GRID_SIZE * (0.4 + static_cast<double>(rand()) / RAND_MAX * 0.4) + 4 // 40%~80%
                : GRID_SIZE * (0.1 + static_cast<double>(rand()) / RAND_MAX * 0.2) + 4; // 10%~30%

            std::cout << "[" << i + 1 << "/" << TOTAL << "] 极端情况(" << type << "): " << GRID_SIZE << "x" << GRID_SIZE;
        }

        // 创建网格和生成器
        GridPlane grid(GRID_SIZE);
        TestDataGenerator generator(GRID_SIZE, std::time(nullptr) + i);

        // 生成测试场景（假设 scenario_type=0 是普通，1 是极端）
        generator.generate_test_scenario(grid, NUM_AGENTS, NUM_OBSTACLES, (i < TOTAL_NORMAL) ? 0 : 1);


        // 保存结果
        std::cout << " | 障碍:" << NUM_OBSTACLES << " | 已保存\n";
    }

    std::cout << "所有测试数据已生成并保存到 results.txt\n";
    return 0;
}




