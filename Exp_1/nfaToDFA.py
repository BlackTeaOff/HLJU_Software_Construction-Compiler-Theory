# 未完成(后半部分为AI生成, 也可以用)

nfa = { # nfa图通过嵌套字典来存储, 键:值
    0: {'a': [0, 1], 'b': [0, 2]}, # 左面是状态, 右面是另一个字典, 保存这个状态输入什么能到哪些状态 
    1: {'a': [3],    'b': []}, # 例如: nfa[0]返回的是它的值, 也就是另一个字典
    2: {'a': [],     'b': [3]}, # nfa[0]['a']返回的就是[0, 1]
    3: {'a': [3],    'b': [3]}
}
end_state = 3

start_state = frozenset([0]) # 不可变集合, 可以放到字典里. 起始状态{0}

unprocessed_queue = [start_state] # 列表, 找到但还未被探索的状态的列表

discovered_states = {start_state} # 集合, 找到的状态的集合(防止把重复的集合放到unprocessed里)

dfa = {} # 字典, 存放状态读什么字符能到什么状态

# 子集法构造DFA
while len(unprocessed_queue) > 0: # 如果有找到还未被探索的状态就继续
    current_state = unprocessed_queue.pop(0) # 出队未被探索的状态, 设为当前状态

    dfa[current_state] = {} # 初始化当前状态的字典

    for char in ['a', 'b']: # 给当前状态输入a或b, 看它能到哪个状态(相当于Ia, Ib)
        next_states = set() # 存放当前状态输入a或b之后能到的下一个状态集合

        for state in current_state: # current_state是一个集合(例如{0, 1}), 遍历里面的每一个状态
            next_states.update(nfa[state][char]) # 去nfa图里找这个状态输入字符能到什么状态, 存入next_state
        
        next_state = frozenset(next_states) # 变为不可变集合, 方便存入字典

        dfa[current_state][char] = next_state

        if next_state not in discovered_states: # 如果新发现的这个状态集不在已发现的状态集里(防止unprocessed里再出现一样的集合)
            discovered_states.add(next_state) # 添加到已发现的集合里
            unprocessed_queue.append(next_state) # 放到未被探索的队列里

# 找终态的集合
dfa_final_states = []
for state in discovered_states:
    if end_state in state:
        dfa_final_states.append(state)


for state, moves in dfa.items():
    print(f"状态{set(state)}: Input(a){set(moves['a'])}, Input(b){set(moves['b'])}")

print("\nDFA终态有:", [set(s) for s in dfa_final_states])

# 以下是原封不动复制AI生成的代码

# ==========================================
# 前置准备：把集合转成好操作的 List
# （紧接着你第二步的代码往下写）
# ==========================================
# 把所有的 DFA 状态分成两组：终态组 和 非终态组
accept_group = set(dfa_final_states)
non_accept_group = set(discovered_states) - accept_group

# 初始划分大集合（过滤掉空的集合）
partitions = [group for group in[accept_group, non_accept_group] if group]

# 辅助函数：找出一个状态当前属于哪个组（返回组的索引）
def get_group_index(state, current_partitions):
    for i, group in enumerate(current_partitions):
        if state in group:
            return i
    return -1

# ==========================================
# 第三步：Hopcroft 划分法（DFA 最小化）
# ==========================================
changed = True
while changed:
    changed = False
    new_partitions =[]
    
    # 遍历当前的所有组
    for group in partitions:
        split_dict = {} # 用来记录"去向特征"相同的状态
        
        for state in group:
            # 看看这个状态吃 a 和 b 分别去了哪个组
            target_a = dfa[state]['a']
            target_b = dfa[state]['b']
            
            # 它的"去向特征/签名"：(去向a的组号, 去向b的组号)
            signature = (get_group_index(target_a, partitions), get_group_index(target_b, partitions))
            
            # 按特征把它们分进不同的新小队
            if signature not in split_dict:
                split_dict[signature] = set()
            split_dict[signature].add(state)
            
        # 把分好的小队加入新的划分中
        new_partitions.extend(list(split_dict.values()))
        
    # 如果组的数量变多了，说明刚才发生了分裂，还得继续检查
    if len(new_partitions) > len(partitions):
        changed = True
        partitions = new_partitions

# ----- 构造最终的最小化 DFA 状态矩阵 -----
min_dfa_transitions = {}
# 为了方便看，我们给每个最小化后的新状态重新编个号(0, 1, 2...)
state_to_min_id = {state: get_group_index(state, partitions) for state in discovered_states}

for group in partitions:
    rep = list(group)[0] # 随便从组里挑一个代表
    group_id = state_to_min_id[rep]
    target_a = state_to_min_id[dfa[rep]['a']]
    target_b = state_to_min_id[dfa[rep]['b']]
    min_dfa_transitions[group_id] = {'a': target_a, 'b': target_b}

min_start_state = state_to_min_id[start_state]
min_accept_states = {state_to_min_id[s] for s in dfa_final_states}

print("\n====== 最小化 DFA 状态转移矩阵 ======")
for state_id, moves in min_dfa_transitions.items():
    is_accept = "(终态)" if state_id in min_accept_states else ""
    is_start = "(初态)" if state_id == min_start_state else ""
    print(f"新状态 {state_id} {is_start}{is_accept}: 遇 a 到 {moves['a']}, 遇 b 到 {moves['b']}")

# ==========================================
# 第四步：测试符号串匹配程序
# ==========================================
def match_string(min_dfa, start_state, accept_states, test_str):
    current = start_state
    for char in test_str:
        if char not in ['a', 'b']:
            return 0 # 遇到非法字符直接失败
        current = min_dfa[current][char]
        
    if current in accept_states:
        return 1
    return 0

print("\n====== 第四步：测试符号串是否合法 ======")
# 测试用例：必须包含 aa 或者 bb 才算合法！
test_cases =[
    "a",         # 0 (不合法，没包含 aa 或 bb)
    "ab",        # 0 (不合法)
    "aa",        # 1 (合法！)
    "bb",        # 1 (合法！)
    "abaabb",    # 1 (合法！中间有 aa 和 bb)
    "baba",      # 0 (不合法)
    "aabaa"      # 1 (合法！)
]

for tc in test_cases:
    result = match_string(min_dfa_transitions, min_start_state, min_accept_states, tc)
    status = "合法 (1)" if result == 1 else "不合法 (0)"
    print(f"测试串 '{tc}': \t{status}")