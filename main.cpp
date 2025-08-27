#include<iostream>
#include <set>
#include <queue>
#include <vector>
#include <tuple>
#include <map>
#include <algorithm>
#include<time.h>
#include<fstream>

using Position = std::tuple<int, int>;
using Path = std::vector<Position>;
using PositionSet = std::set<Position>;


const std::vector<std::string> WAY = { "BFS", "A_star", "A_star_amend" };

struct StartAndEnd
{
	Position start;
	Position end;
	int distance;
	StartAndEnd(Position _start, Position _end) {
		start = _start;
		end = _end;
		distance = abs(std::get<0>(start) - std::get<0>(end)) + abs(std::get<1>(start) - std::get<1>(end));
	}

};

class GridPlane {
public:
	int grid_size;//网格大小
	int cost;//总代价
	int cross;//跨越已经占用节点次数
	int PathDistance;//路径总长度
	double TIME;//运行时间
	int start_end_num ;
	std::string runWay;//运行算法
	PositionSet obstract;//障碍物
	PositionSet occupied_nodes;//记录被占用节点
	GridPlane(int grid_size) {
		this->grid_size = grid_size;
		cost = 0;
		cross = 0;
		PathDistance = 0;
		start_end_num=0;
	}


	//添加障碍物
	void add_Obstract(Path obstract) {
		for (auto it = obstract.begin(); it != obstract.end(); ++it) {
			this->obstract.insert(*it);
		}
	}
	void clear_Occupied() {
		occupied_nodes.clear();
	}

	// 将当前数据写入文件（追加模式）
	void saveResultToFile(const std::string filename = "results.txt") {
		bool isFirstWrite = false;
		std::ifstream checkFile(filename);
		if (!checkFile.is_open() || checkFile.peek() == std::ifstream::traits_type::eof()) {
			isFirstWrite = true;
		}
		checkFile.close();
		std::ofstream file(filename, std::ios::app); // std::ios::app 表示追加

		if (!file.is_open()) {
			std::cerr << "无法打开文件: " << filename << std::endl;
			return;
		}

		// 如果是初次写入，添加CSV表头
		if (isFirstWrite) {
			file << "网格大小,总代价,重叠路径,路径长度,障碍物数量,起点终点对数,运行时间,算法\n";
			std::cout << "创建新文件并添加表头" << std::endl;
		}



		// 写入数据（CSV 格式，便于 Excel 或 Python 分析）
		file << grid_size << ","
			<< cost << ","
			<< cross << ","
			<< PathDistance << ","
			<< obstract.size() << ","
			<<start_end_num<<","
			<< TIME << ","
			<< runWay << "\n";

		file.close();
		std::cout << "结果已保存到 " << filename << std::endl;
	}




	//.........工具函数............................................................//
	//返回相邻节点
	Path get_Neighbors(Position node) {
		Path dir{
			std::make_tuple(0,1),
			std::make_tuple(1,0),
			std::make_tuple(0,-1),
			std::make_tuple(-1,0)
		};
		Path neighbors;
		for (auto it = dir.begin(); it != dir.end(); it++) {
			auto [dir_x, dir_y] = *it;
			auto [x, y] = node;
			if (dir_x + x >= 0 && dir_y + y >= 0 && dir_x + x < grid_size && dir_y + y < grid_size) {
				neighbors.push_back(std::make_tuple(dir_x + x, dir_y + y));
			}
		}


		return neighbors;


	}

	//曼哈顿距离
	static int manhattan_distance(Position start, Position end) {

		return abs(std::get<0>(start) - std::get<0>(end)) + abs(std::get<1>(start) - std::get<1>(end));

	}

	//...............工具函数........................................................//


	//BFS算法
	Path BFS(Position start, Position end) {
		std::vector<std::vector<bool>> visted(grid_size, std::vector<bool>(grid_size, false));//访问状态数组
		std::vector<Path> prev(grid_size, Path(grid_size));//记录节点的前驱节点
		std::queue<Position> vis;
		vis.push(start);
		visted[std::get<0>(start)][std::get<1>(start)] = true;
		prev[std::get<0>(start)][std::get<1>(start)] = Position(-1, -1);


		while (!vis.empty()) {
			auto  next = vis.front();
			vis.pop();
			if (next == end) {
				//找到了终点回溯
				Path path;
				auto current = next;
				while (current != Position(-1, -1))
				{
					if (occupied_nodes.count(current)) {
						cost += 4;
						cross += 1;
					}
					else cost += 1;
					occupied_nodes.insert(current);//将该路径上的节点存放到已被占用节点里
					path.push_back(current);
					//通过回溯数组记录路径
					current = prev[std::get<0>(current)][std::get<1>(current)];
				}
				std::reverse(path.begin(), path.end());
				PathDistance += path.size();
				return path;
			}
			auto neighbors = get_Neighbors(next);

			for (auto neighbor : neighbors) {
				int nx = std::get<0>(neighbor);
				int ny = std::get<1>(neighbor);
				if (!visted[nx][ny] && !obstract.count(std::make_tuple(nx, ny))) {
					vis.push(neighbor);
					visted[nx][ny] = true;
					prev[nx][ny] = next;


				}
			}

		}
		//没有找到路径
		return {};


	}




	//A*算法
	Path A_star(Position start, Position end) {
		struct Node {
			int x, y;//坐标
			int g, h, f;//f(n) = g(n)+h(n)  其中f(n)为预估代价,g(n)为起点到该点的实际代价,h(n)为公式计算出来的最短路径
			Node* parent;//用于记录节点的上一个节点
			Node(int x, int y, Node* parent = nullptr)
				: x(x), y(y), g(0), h(0), f(0), parent(parent) {}

			bool operator<(const Node& other) const {
				return f > other.f; // 注意：这是为了最小堆
			}
		};

		// 比较函数对象
		auto node_cmp = [](const Node* a, const Node* b) { return *a < *b; };

		std::priority_queue<Node*, std::vector<Node*>, decltype(node_cmp)> open_set(node_cmp);

		std::map<Position, Node*> all_nodes; // 管理所有节点内存（节点坐标与实际信息对应）
		PositionSet close_set;

		Node* start_node = new Node(std::get<0>(start), std::get<1>(start));
		start_node->g = 0;
		start_node->h = manhattan_distance(start, end);
		start_node->f = start_node->g + start_node->h;
		open_set.push(start_node);
		all_nodes[start] = start_node;

		while (!open_set.empty()) {
			Node* current = open_set.top();
			open_set.pop();

			//如果已经到达end，返回路径
			if (current->x == std::get<0>(end) && current->y == std::get<1>(end)) {
				Path path;
				for (Node* node = current; node != nullptr; node = node->parent) {
					if (occupied_nodes.count(Position(node->x, node->y))) {
						cost += 4;
						cross += 1;
					}
					else cost += 1;
					path.push_back(std::make_tuple(node->x, node->y));
					occupied_nodes.insert(std::make_tuple(node->x, node->y));
				}
				std::reverse(path.begin(), path.end());
				PathDistance += path.size();

				// 清理内存
				for (auto& pair : all_nodes) {
					delete pair.second;
				}
				return path;
			}

			close_set.insert(std::make_tuple(current->x, current->y));

			auto neighbors = get_Neighbors(std::make_tuple(current->x, current->y));
			for (auto& neighbor : neighbors) {
				auto [x, y] = neighbor;
				auto neighbor_pos = std::make_tuple(x, y);

				if (close_set.count(neighbor_pos) || obstract.count(neighbor_pos)) {
					continue;
				}

				int tentative_g = current->g + 1;
				Node* neighbor_node = nullptr;

				if (!all_nodes.count(neighbor_pos)) {
					neighbor_node = new Node(x, y, current);
					all_nodes[neighbor_pos] = neighbor_node;
				}
				else {
					neighbor_node = all_nodes[neighbor_pos];
					if (tentative_g >= neighbor_node->g) {
						continue;
					}
				}

				neighbor_node->parent = current;
				neighbor_node->g = tentative_g;
				neighbor_node->h = manhattan_distance(neighbor_pos, end);
				neighbor_node->f = neighbor_node->g + neighbor_node->h;

				open_set.push(neighbor_node);
			}
		}

		// 清理内存
		for (auto& pair : all_nodes) {
			delete pair.second;
		}
		return {};
	}

	//A*优化算法——将cost也考虑进A*算法的优先条件
	Path A_star_amend(Position start, Position end) {
		struct Node {
			int x, y;
			int g, h, f;
			Node* parent;
			Node(int x, int y, Node* parent = nullptr, int bypass = 0)
				: x(x), y(y), g(0), h(0), f(0), parent(parent) {}

			bool operator<(const Node& other) const {
				return f > other.f;
			}
		};

		auto node_cmp = [](const Node* a, const Node* b) { return *a < *b; };
		std::priority_queue<Node*, std::vector<Node*>, decltype(node_cmp)> open_set(node_cmp);
		std::map<Position, Node*> all_nodes;
		PositionSet close_set;

		Node* start_node = new Node(std::get<0>(start), std::get<1>(start));
		start_node->h = manhattan_distance(start, end);
		start_node->f = start_node->h;
		open_set.push(start_node);
		all_nodes[start] = start_node;

		while (!open_set.empty()) {
			Node* current = open_set.top();
			open_set.pop();

			if (current->x == std::get<0>(end) && current->y == std::get<1>(end)) {
				Path path;
				for (Node* node = current; node != nullptr; node = node->parent) {
					Position pos(node->x, node->y);
					if (occupied_nodes.count(pos)) {
						cost += 4;
						cross += 1;
					}
					else {
						cost += 1;
					}
					path.push_back(pos);
					occupied_nodes.insert(pos);
				}
				std::reverse(path.begin(), path.end());
				PathDistance += path.size();

				// 清理内存
				for (auto& pair : all_nodes) delete pair.second;
				return path;
			}

			//将已经探索过的节点加入close_set
			close_set.insert(std::make_tuple(current->x, current->y));

			//探索邻居节点
			for (auto& neighbor : get_Neighbors(std::make_tuple(current->x, current->y))) {
				auto [x, y] = neighbor;
				auto neighbor_pos = std::make_tuple(x, y);

				// 跳过障碍物和已关闭节点
				if (obstract.count(neighbor_pos) || close_set.count(neighbor_pos)) {
					continue;
				}

				// 检查是否是已占用节点
				bool is_occupied = occupied_nodes.count(neighbor_pos);

				// 正常处理节点
				int move_cost = is_occupied ? 4 : 1;
				int tentative_g = current->g + move_cost;

				Node* neighbor_node = nullptr;
				if (!all_nodes.count(neighbor_pos)) {
					neighbor_node = new Node(x, y, current);
					all_nodes[neighbor_pos] = neighbor_node;
				}
				else {
					neighbor_node = all_nodes[neighbor_pos];
					if (tentative_g >= neighbor_node->g) {
						continue;
					}
				}

				neighbor_node->parent = current;
				neighbor_node->g = tentative_g;
				neighbor_node->h = manhattan_distance(neighbor_pos, end);
				neighbor_node->f = neighbor_node->g + neighbor_node->h;

				open_set.push(neighbor_node);
			}
		}

		// 清理内存
		for (auto& pair : all_nodes) delete pair.second;
		return {};
	}



	int find_All_Path(std::vector<StartAndEnd> pathNode, int way) {
		clock_t start_time, end_time;
		start_time = clock();
		int distance = 0;
		start_end_num = pathNode.size();
		if (way == 0) {
			for (int it = 0; it < pathNode.size(); it++) {
				auto start_pos = pathNode[it].start;
				auto end_pos = pathNode[it].end;
				auto  path = BFS(start_pos, end_pos);
				std::cout << "第" << it + 1 << "条路径:";
				if (path.empty()) {
					std::cout << "未找到可用路径!  ";
					return 0;//没有找到路径，说明障碍物生成有误，为无效数据。
				}
				std::cout << "distance:  " << path.size();
				for (auto node : path) {
					std::cout << "[" << std::get<0>(node) << " " << std::get<1>(node) << "]  ";
				}
				std::cout << "\n";

			}

		}
		else if (way == 1) {
			for (int it = 0; it < pathNode.size(); it++) {
				auto start_pos = pathNode[it].start;
				auto end_pos = pathNode[it].end;
				auto  path = A_star(start_pos, end_pos);
				std::cout << "第" << it + 1 << "条路径:";
				if (path.empty()) {
					std::cout << "未找到可用路径!  \n";
					return 0;
				}
				std::cout << "distance:  " << path.size();
				for (auto node : path) {
					std::cout << "[" << std::get<0>(node) << " " << std::get<1>(node) << "]  ";
				}
				std::cout << "\n";
			}


		}
		else {
			for (int it = 0; it < pathNode.size(); it++) {
				auto start_pos = pathNode[it].start;
				auto end_pos = pathNode[it].end;
				auto  path = A_star_amend(start_pos, end_pos);
				std::cout << "第" << it + 1 << "条路径:";
				if (path.empty()) {
					std::cout << "未找到可用路径!  \n";
					return 0;
				}
				std::cout << "distance:  " << path.size();
				for (auto node : path) {
					std::cout << "[" << std::get<0>(node) << " " << std::get<1>(node) << "]  ";
				}
				std::cout << "\n";
			}


		}
		std::cout << "总路径长度：" << PathDistance << std::endl;
		std::cout << "总代价cost：" << cost << std::endl;
		std::cout << "重叠路径：" << cross << std::endl;
		end_time = clock();
		TIME = (double)(end_time - start_time) / CLOCKS_PER_SEC;
		std::cout << "运行时间：" << TIME << " s " << std::endl;
		runWay = WAY[way];
		saveResultToFile();
		clear_Occupied();
		cost = 0;
		cross = 0;
		PathDistance = 0;
		TIME = 0;
		return distance;
	}

};



