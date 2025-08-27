# plot_results_final_v3.py
import pandas as pd
import matplotlib.pyplot as plt

# 设置中文字体
plt.rcParams['font.sans-serif'] = ['SimHei', 'Arial Unicode MS', 'DejaVu Sans']
plt.rcParams['axes.unicode_minus'] = False

# 正确列名
columns = [
    'grid_size', 'cost', 'cross', 'PathDistance',
    'obstract', 'num_pairs', 'TIME', 'algorithm'
]

def load_data(filename='results.txt'):
    try:
        data = pd.read_csv(filename, sep=',', names=columns, comment='#', skipinitialspace=True)
    except Exception as e:
        print(f"❌ 文件读取失败: {e}")
        raise

    numeric_cols = ['grid_size', 'cost', 'cross', 'PathDistance', 'obstract', 'num_pairs', 'TIME']
    for col in numeric_cols:
        data[col] = pd.to_numeric(data[col], errors='coerce')
    data.dropna(subset=numeric_cols, inplace=True)
    data = data.astype({'grid_size': int, 'num_pairs': int})

    print(f"✅ 成功加载 {len(data)} 条数据")
    return data

def plot_comparison(data):
    algorithms = data['algorithm'].unique()

    # 按 num_pairs 和 algorithm 聚合（直接用于第4图）
    summary = data.groupby(['num_pairs', 'algorithm']).agg({
        'cost': 'mean',
        'cross': 'mean',
        'TIME': 'mean'
    }).reset_index()

    # 对 num_pairs 排序，确保折线图顺序正确
    summary = summary.sort_values('num_pairs')

    fig, axs = plt.subplots(2, 2, figsize=(12, 10))
    fig.suptitle('📊 路径规划算法性能对比（清晰趋势版）', fontsize=16, fontweight='bold')

    colors = {'BFS': '#FF6B6B', 'A_star': '#4ECDC4', 'A_star_amend': '#45B7D1'}

    # --- 图1: 路径总代价 ---
    ax = axs[0, 0]
    for algo in algorithms:
        df_algo = summary[summary['algorithm'] == algo]
        ax.plot(df_algo['num_pairs'], df_algo['cost'], marker='o', label=algo, color=colors.get(algo), linewidth=2)
    ax.set_title('1. 路径总代价 vs 路径对数')
    ax.set_xlabel('起点终点对数')
    ax.set_ylabel('总代价')
    ax.legend()
    ax.grid(True, alpha=0.3)

    # --- 图2: 重叠路径次数 ---
    ax = axs[0, 1]
    for algo in algorithms:
        df_algo = summary[summary['algorithm'] == algo]
        ax.plot(df_algo['num_pairs'], df_algo['cross'], marker='s', label=algo, color=colors.get(algo), linewidth=2)
    ax.set_title('2. 重叠路径次数 vs 路径对数')
    ax.set_xlabel('起点终点对数')
    ax.set_ylabel('穿越次数')
    ax.legend()
    ax.grid(True, alpha=0.3)

    # --- 图3: 运行时间 ---
    ax = axs[1, 0]
    for algo in algorithms:
        df_algo = summary[summary['algorithm'] == algo]
        ax.plot(df_algo['num_pairs'], df_algo['TIME'], marker='^', label=algo, color=colors.get(algo), linewidth=2)
    ax.set_title('3. 运行时间 vs 路径对数')
    ax.set_xlabel('起点终点对数')
    ax.set_ylabel('时间 (秒)')
    ax.legend()
    ax.grid(True, alpha=0.3)

    # --- 图4: 重叠次数 vs 起点终点对数（折线图，趋势更明显）---
    ax = axs[1, 1]
    for algo in algorithms:
        df_algo = summary[summary['algorithm'] == algo]
        # ✅ 使用折线图，清晰展示 cross 随 num_pairs 的变化趋势
        ax.plot(df_algo['num_pairs'], df_algo['cross'],
                marker='d', label=algo, color=colors.get(algo), linewidth=2, markersize=6)

    ax.set_title('4. 冲突次数随任务规模变化趋势')
    ax.set_xlabel('起点终点对数')
    ax.set_ylabel('重叠路径次数 (Cross)')
    ax.legend()
    ax.grid(True, alpha=0.3)

    plt.tight_layout()
    plt.savefig('algorithm_trend_clear.png', dpi=300, bbox_inches='tight')
    print("✅ 图表已保存为 'algorithm_trend_clear.png'")
    plt.show()

# 主函数
if __name__ == '__main__':
    try:
        data = load_data('results.txt')
        plot_comparison(data)
    except FileNotFoundError:
        print("❌ 找不到 results.txt")
    except Exception as e:
        print(f"❌ 错误: {e}")