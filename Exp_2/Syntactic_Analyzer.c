#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdbool.h>

typedef struct {
    char left; // 产生式左部非终结符
    char right[20]; // 产生式右部符号串
} Production; // 空串符号(不在ASCII中, 处理时变成@, 可直接用ASCII作为索引使用)和E'等符号会被规范成单个符号

Production prods[100]; // 所有产生式数组
int prod_count = 0; // 产生式总数

// 记录终结符和非终结符的数组(后面要遍历终结符和非终结符, 如果没有这个就需要遍历产生式找, 麻烦)
bool is_NT[256] = {false}; // Non_Terminal-非终结符
bool is_T[256] = {false}; // Terminal-终结符
// 256是ACSII码的上限, 存终结符和非终结符都用ASCII作为下标(索引)

// 映射表(用于处理E', T'这类非终结符)
char map[256] = {0}; // 记录新起的别名对应的原始字母, map['Z'] = 'E', 代表把E'换成了Z来处理(不用存'因为存进来的一定带')
char current_alias = 'Z'; // 别名从Z开始倒序分配(因为后面的字母不常用)

// 字符串子串替换, 用来把产生式里T'E'替换为一个ASCII字母, 空串符号替换为@
void replace_substring(char *str, char *old_str, char *new_str) { // 整个字符串(产生式), 要替换掉的字符串(T'E'), 要换上去的字符串
    char temp[100]; // 临时存放拼装的字符串
    char *pos; // 指向旧串开始位置的指针

    if (!(pos = strstr(str, old_str))) { // Basecase, 递归终止条件, strstr找str里有没有old_str(没有就不用替换了)
        return;
    }

    strncpy(temp, str, pos - str); // pos-str是旧串到串头有多少元素, 把这些字符复制到temp里(要替换的字符串之前的内容放到temp)
    temp[pos - str] = '\0'; // strncpy不会填充\0'
    sprintf(temp + (pos - str), "%s%s", new_str, pos + strlen(old_str)); // 向temp[pos-str](末尾)拼接新字符串和旧字符串后面的内容
    strcpy(str, temp); // 拼好的字符串放回str

    replace_substring(str, old_str, new_str); // 如果里面有多个old_str, 就需要递归调用, 直至在str里找不到这个字符串为止
}

// 打印符号, 如果是被替换的就打印替换之前的, @就打印空串, 其他正常打印 
void print_symbol(unsigned char c) { // unsigned char范围0-255, 正好对应ASCII, signed char会变成负数
    if (c == '@') { // 遇到@打印空串符号
        printf("ε");
    } else if (map[c] != 0) { // 如果映射表里有就打印映射表里的(之前初始化为0了)
        printf("%c'", map[c]);
    } else {
        printf("%c", c);
    }
}

void read_grammar(char *filename) {
    FILE *fp = fopen(filename, "r");
    if (!fp) {
        printf("无法打开文件!");
        exit(1);
    }

    char line[100];
    while (fgets(line, sizeof(line), fp)) {
        // 去除换行符, 后面判断字符的时候会把换行符也算进去
        line[strcspn(line, "\r\n")] = '\0';

        replace_substring(line, " ", ""); // 去空格和空行
        if (strlen(line) == 0) {
            continue;
        }

        // 把空串都替换为@
        replace_substring(line, "ε", "@");
        // printf("%s", line);

        // 把E'T'替换成单个字符的形式
        for (int i = 0; i < strlen(line) - 1; i++) {
            // 大写字母加个'就分配
            if (isupper(line[i]) && line[i + 1] == '\'') {
                char base = line[i]; // 保存原来的字符, 用于保存到映射表中
                char old_str[3] = {base, '\'', '\0'}; // 原字符串需要替换的部分

                char alias = 0; // 存储这个符号的别名
                // 查找之前有没有给这个符号分配过别名
                for (char c = 'Z'; c > current_alias; c--) { // 从最后的Z向前找, 到目前分配到的别名为止
                    if (map[(unsigned char)c] == base) { // 在映射表里能找到就有
                        alias = c; // 将这个符号的别名设为之前分配过的名
                        break;
                    }
                }

                if (alias == 0) { // 没有别名就分配一个别名
                    alias = current_alias--; // 给当前符号分配别名, 并给更新当前可用别名
                    map[(unsigned char)alias] = base; // 别名作为ASCII下标(索引), 里面存原符号
                }

                // printf("%s的别名是%c\n", old_str, alias);

                char new_str[2] = {alias, '\0'}; // 构建要替换上去的字符串(别名)
                replace_substring(line, old_str, new_str);
                i = -1; // 字符串变化, 从头扫描一边
            }
        }

        // 用右箭头分开左右两部分(非终结符和右部符号串)
        char *arrow = strstr(line, "->"); // arrow指向'-'这个字符
        if (arrow) {
            char left = *(arrow - 1); // 解指针, arrow(-)前一个字符就是左面的非终结符(产生式左部)

            char right[100];
            strcpy(right, arrow + 2); // arrow后面的两个字符就是右面的符号串部分, 复制到right数组

            // 存储产生式
            prods[prod_count].left = left;
            strcpy(prods[prod_count].right, right);
            prod_count++;

            // 记录出现过的非终结符和终结符
            is_NT[(unsigned char)left] = true; // 左部非终结符以ASCII为索引, 在数组中存为true
            for (int i = 0; right[i] != '\0'; i++) {
                if (isupper(right[i])) {
                    is_NT[(unsigned char)right[i]] = true; // 右部也有非终结符(大写), 存到数组中
                } else if (right[i] != '@') { // 不是非终结符且不为空就是终结符
                    is_T[(unsigned char)right[i]] = true; // 以ASCII为索引, 在数组中存为true
                }
            }
        }
    }
    fclose(fp);

    for (int i = 0; i < prod_count; i++) {
        printf("产生式%d: ", i + 1);
        print_symbol(prods[i].left);
        printf("->");
        for (int j = 0; prods[i].right[j] != '\0'; j++) {
            print_symbol(prods[i].right[j]);
        }
        printf("\n");
    }

    printf("\n非终结符(NT): ");
    for (int i = 0; i < 256; i++) {
        if (is_NT[i]) {
            print_symbol(i);
            printf(" ");
        }
    }

    printf("\n终结符(T): ");
    for (int i = 0; i < 256; i++) {
        if (is_T[i]) {
            print_symbol(i);
            printf(" ");
        }
    }
    printf("\n");
}

// ASCII作为下标
bool first_set[256][256] = {false}; // [i]是某一个符号的ASCII值(索引), [j]是这个符号的first集里面的元素, true就代表有
bool follow_set[256][256] = {false}; // follow集同理

void calc_first() {
    // 终结符的First集是他自己, 遍历所有终结符is_T, 把他们的first集设为自己
    for (int i = 0; i < 256; i++) {
        if (is_T[i]) { // 是终结符就为true
            first_set[i][i] = true;
        }
    }
    first_set['@']['@'] = true; // 空串的first集是他自己

    // 下面遍历每一个产生式, 求产生式左部非终结符的first集
    // 因为这个非终结符的first集合可能含有其他终结符的first集
    // 所以要不断遍历, 直到每一个非终结符的first集没有任何改变为止
    bool changed; // 记录first集有无变化
    do {
        changed = false;
        for (int i = 0; i < prod_count; i++) { // 遍历每个产生式
            char left = prods[i].left;
            char *right = prods[i].right;

            bool all_empty = true; // 如果产生式右部所有符号都能推空, 那需要把left的First集加上空
            int k = 0;
            while (right[k] != '\0') { // 遍历产生式右面的符号
                char y = right[k];
                // 把这个符号(y)的First集放到左面(left)的First集里
                for (int c = 0; c < 256; c++) { // 没在left的First集里才会放, 而且不为空串才放(只有产生式右部每一个符号都推出空才能放)
                    if (c != '@' && first_set[(unsigned char)y][c] && !first_set[(unsigned char)left][c]) {
                        first_set[(unsigned char)left][c] = true;
                        changed = true;
                    }
                }

                if (!first_set[(unsigned char)y]['@']) { // 如果当前的符号推不出空串, 那就不用向后看了(后面符号被挡住了, 有空才能通过)
                    all_empty = false; // 如果y能推出空串, 那y的first集里一定有空串
                    break;
                }

                k++; // 能推出空看下一个符号
            }
            if (all_empty && !first_set[(unsigned char)left]['@']) { // 所有符号都能推空, 把First集加入空
                first_set[(unsigned char)left]['@'] = true;
                changed = true;
            }

            // for (int i = 0; i < 256; i++) {
            //     if (first_set[(unsigned char)right[0]][i] && !first_set[(unsigned char)left][i]) {
            //         first_set[(unsigned char)left][i] = true;
            //         changed = true;
            //     }
            // }
        }
    } while (changed);
    
    // 按产生式打印会重复打印, 要遍历非终结符表遍历
    // for (int i = 0; i < prod_count; i++) {
    //     printf("\nFirst(");
    //     print_symbol((unsigned char)prods[i].left);
    //     printf(") = {");
    //     bool isFirst = true;
    //     for (int j = 0; j < 256; j++) {
    //         if (first_set[(unsigned char)prods[i].left][j]) {
    //             if (!isFirst) {
    //                 printf(" ,");
    //             }
    //             isFirst = false;
    //             printf("'");
    //             print_symbol(j);
    //             printf("'");
    //         }
    //     }
    //     printf("}");
    // }
}

// 求一串符号串的First集
// 求Follow集时, 要看这个非终结符右面的符号, 把它的First集-空串加入Follow集(终结符的First集是他本身)
// 如果右面的符号能推空, 还要向右继续加, 所以直接求右面符号串的First集, 加到Follow集即可
void get_string_first(char *str, bool *result_set) { // result_set就是这个符号串的first集, ASCII为索引
    for (int i = 0; i < 256; i++) {
        result_set[i] = false;
    }
    if (str[0] == '\0') { // 如果字符串为空, 这串字符串的First集就是空串
        result_set['@'] = true;
        return;
    }

    int k = 0;
    bool all_empty = true; // 如果所有符号都推空, 那需要把空串加入First集里
    while (str[k] != '\0') { // 右面每一个符号遍历First集
        char y = str[k];
        for (int c = 0; c < 256; c++) {
            if (c != '@' && first_set[(unsigned char)y][c]) { // 右面非终结符每一个都能推出空的时候才能向First集加入空串
                result_set[c] = true;
            }
        }
        if (!first_set[(unsigned char)y]['@']) { // 如果当前字符推不出空串, 就不用向后找了(被挡住了)
            all_empty = false;
            break;
        }
        k++;
    }
    if (all_empty) {
        result_set['@'] = true; // 所有符号都能推出空串, 那First集里就包含空串
    }
}

void calc_follow() {
    follow_set[(unsigned char)prods[0].left]['#'] = true; // 起始符号的Follow集加#

    // 求Follow集可能用到其他符号的Follow集, 那个符号的Follow集可能还没求, 所以要迭代, 直到集合不改变
    bool changed;
    do {
        changed = false;
        for (int i = 0; i < prod_count; i++) { // 遍历每个产生式
            char left = prods[i].left;
            char *right = prods[i].right;
            int len = strlen(right);

            for (int j = 0; j < len; j++) { // 遍历产生式右部的每个符号(求Follow集看右面)
                char y = right[j];
                if (is_NT[(unsigned char)y]) { // 如果是非终结符就求它的Follow集
                    bool string_first_set[256]; // 这个非终结符右边所有符号的First集(有的符号可能推空, 就要继续看后面的First集)
                    get_string_first(right + j + 1, string_first_set); // 里面处理了\0

                    // 把后面符号的First集(除了空)加到Follow集里(终结符的First集是自己, 而且它推不出空, 会break)
                    for (int c = 0; c < 256; c++) {
                        if (c != '@' && string_first_set[c] && !follow_set[(unsigned char)y][c]) {
                            follow_set[(unsigned char)y][c] = true;
                            changed = true;
                        }
                    }

                    // 如果它右面符号串都能推出空串(只有all_empty的情况, first_set里才有空串)
                    // 把Follow(left)的元素加入Follow(当前元素y)
                    if (string_first_set['@']) {
                        for (int c = 0; c < 256; c++) {
                            if (follow_set[(unsigned char)left][c] && !follow_set[(unsigned char)y][c]) { // 在left里但不在y里
                                follow_set[(unsigned char)y][c] = true;
                                changed = true;
                            }
                        }
                    }
                }
            }
        }
    } while (changed);

    // for (int i = 0; i < prod_count; i++) {
    //     printf("\nFollow(");
    //     print_symbol((unsigned char)prods[i].left);
    //     printf(") = {");
    //     bool isFirst = true;
    //     for (int j = 0; j < 256; j++) {
    //         if (follow_set[(unsigned char)prods[i].left][j]) {
    //             if (!isFirst) {
    //                 printf(", ");
    //             }
    //             isFirst = false;
    //             printf("'%c'", j);
    //         }
    //     }
    //     printf("}");
    // }
}

// 最多100个产生式
bool select_set[100][256] = {false};

// 一个产生式的Select集不会影响其他产生式的Select集, 所以不用while循环和changed, 一次遍历产生式即可
void calc_select() {
    for (int i = 0; i < prod_count; i++) {
        char left = prods[i].left;
        char *right = prods[i].right;
        bool string_first_set[256];
        get_string_first(right, string_first_set); // 算出每个产生式右部整体的first集

        for (int c = 0; c < 256; c++) {
            if (c != '@' && string_first_set[c]) { // 后面推不出空, Select集就是后面符号的First集
                select_set[i][c] = true;
            }
        }

        // 后面能推空(所有符号都能推空), 把产生式左部的Follow集加到当前产生式(i)的Select集
        if (string_first_set['@']) {
            for (int c = 0; c < 256; c++) {
                if (follow_set[(unsigned char)left][c]) {
                    select_set[i][c] = true;
                }
            }
        }
    }
}

int analyze_table[256][256]; // 预测分析表, table[非终结符][终结符] = 产生式编号
// 根据Select集构建预测分析表, 遍历每个产生式的Select集, 将table[产生式左侧非终结符][Select集里对应终结符] = 产生式编号
void build_table() {
    for (int i = 0; i < 256; i++) {
        for (int j = 0; j < 256; j++) {
            analyze_table[i][j] = -1; // 因为产生式索引为0
        }
    }

    for (int i = 0; i < prod_count; i++) {
        char left = prods[i].left;
        for (int c = 0; c < 256; c++) {
            if (select_set[i][c]) {
                analyze_table[(unsigned char)left][c] = i;
            }
        }
    }
}

// print_symbol只能把字符直接输出到终端
// 要格式化打印, 所以要把字符(转换后的)存到数组中返回给上层打印
int sprintf_symbol(char *buffer, unsigned char c) { 
    if (c == '@') { // 是空串就向数组里面放空串符号
        return sprintf(buffer, "ε");
    }
    if (map[c]) {
        return sprintf(buffer, "%c'", map[c]);
    }
    return sprintf(buffer, "%c", c);
}

void print_table() {
    // 表里的终结符(在表的最上栏)
    char T[20];
    int T_count = 0;
    for (int i = 0; i < 256; i++) {
        if (is_T[i]) {
            T[T_count++] = i;
        }
    }
    T[T_count++] = '#'; // Follow集多出的#

    // for (int i = 0; T[i] != '#'; i++) {
    //     printf("\n%c ", T[i]);
    // }
    printf("\n%-8s", ""); // 左对齐, 8格
    for (int i = 0; i < T_count; i++) {
        char b[10]; // 用来存放转换完的字符(内部空存为@, 转换出来就是空串符号)
        sprintf_symbol(b, T[i]);
        printf("%-8s", b);
    }
    printf("\n");

    // 遍历非终结符, 在表的最左栏
    for (int i = 0; i < 256; i++) {
        if (is_NT[i]) { // 打印一个非终结符的一行
            char NT[10];
            sprintf_symbol(NT, i); // 把被替换的非终结符替换回来放到NT

            printf("%-8s", NT);
            // 每一个非终结符, 遍历上面的终结符, 去预测分析表里找对应产生式(analyze_table[i][T[j]])
            for (int j = 0; j < T_count; j++) {
                int prod_id = analyze_table[i][(unsigned char)T[j]];
                if (prod_id != -1) { // 不是-1代表非终结符i和终结符T[j]对应一个产生式
                    char right[20] = "->"; // 拼接产生式右部字符串
                    for (int k = 0; prods[prod_id].right[k] != '\0'; k++) { // 遍历产生式右部字符串
                        char temp[10];
                        sprintf_symbol(temp, prods[prod_id].right[k]); // 替换后的字符放入temp
                        strcat(right, temp); // 把这个字符出拼到right后面
                    }
                    printf("%-8s", right);
                } else {
                    printf("%-8s", "0"); // 分析表中是-1代表这两个符号没有产生式
                }
            }
            printf("\n");
        }
    }
}

// 识别符号串
void analyze(char *input) {
    char stack[100]; // 分析符号栈
    int top = 0; // 栈顶指针
    stack[top++] = '#'; // 栈底#
    stack[top++] = prods[0].left; // 初始非终结符进栈

    int p = 0; // 输入串指针, 指向还未分析的第一个符号
    int step = 1; // 步骤

    printf("\n%-8s %-18s %-20s %-15s\n", "步骤", "分析式", "剩余符号串", "所用产生式");

    // 分析过程
    while (1) {
        char X = stack[top - 1]; // 从符号栈顶取出一个字符
        char a = input[p]; // 从输入串(指向未分析的部分)取出一个字符

        // 拼接当前符号栈和输入串到数组里(必须放到数组, 否则不能格式化输出)
        char stack_str[100] = "";
        char remaining_input[100] = "";
        for (int i = 0; i < top; i++) { // 从底向顶遍历栈, 将符号替换回去后放入数组
            char b[10];
            sprintf_symbol(b, stack[i]);
            strcat(stack_str, b);
        }
        for (int i = p; input[i] != '\0'; i++) { // 遍历输入串未分析的部分, 符号替换并放入数组
            char b[10];
            sprintf_symbol(b, input[i]);
            strcat(remaining_input, b);
        }

        if (X == '#' && a == '#') { // 都剩下#, 接受
            printf("%-6d %-15s %-15s %-15s\n", step++, stack_str, remaining_input, "接受");
            printf("Yes\n");
            break;
        }

        if (X == a) { // 匹配
            char action[20]; // 存放所用产生式那一列的数据
            sprintf(action, "%c匹配", a);
            printf("%-6d %-15s %-15s %-15s\n", step++, stack_str, remaining_input, action);
            top--; // 匹配后栈顶出栈
            p++; // 输入字符串去掉一个
        } else if (is_NT[(unsigned char)X]) { // 不匹配就去查预测分析表(不匹配必须是非终结符, 非终结符通过产生式换成终结符)
            int prod_id = analyze_table[(unsigned char)X][(unsigned char)a]; // 查这个非终结符和终结符对应的产生式
            if (prod_id != -1) { // 有对应产生式, 则打印产生式, 把当前栈顶退栈并逆序入栈产生式右部
                char action[30] = "";
                char left[10]; // 拼接产生式
                sprintf_symbol(left, prods[prod_id].left);
                strcat(action, left);
                strcat(action, "->");
                for (int k = 0; prods[prod_id].right[k] != '\0'; k++) {
                    char temp[10];
                    sprintf_symbol(temp, prods[prod_id].right[k]);
                    strcat(action, temp);
                }

                printf("%-6d %-15s %-15s %-15s\n", step++, stack_str, remaining_input, action);

                // 符号栈栈顶出栈, 产生式右部逆序进栈
                top--;
                if (prods[prod_id].right[0] != '@') { // 空串不入栈, 直接把栈顶元素出栈(相当于变成了空)
                    for (int k = strlen(prods[prod_id].right) - 1; k >= 0; k--) {
                        stack[top++] = prods[prod_id].right[k];
                    }
                }
            } else { // 对应上面-1的if, 没有对应产生式, 出错
                printf("%-6d %-15s %-15s %-15s\n", step++, stack_str, remaining_input, "出错");
                printf("No\n");
                break;
            }
        } else { // 对应上面判断非终结符的if, 栈顶不是非终结符, 出错
            printf("%-6d %-15s %-15s %-15s\n", step++, stack_str, remaining_input, "出错");
            printf("No\n");
            break;
        }
    }
}

int main() {
    read_grammar("source.txt");
    calc_first();
    calc_follow();

    for (int i = 0; i < 256; i++) {
        if (is_NT[i]) {
            printf("\nFirst(");
            print_symbol(i);
            printf(") = {");
            bool isFirst = true;
            for (int j = 0; j < 256; j++) {
                if (first_set[i][j]) {
                    if (!isFirst) {
                        printf(", ");
                    }
                    printf("'");
                    print_symbol(j);
                    printf("'");
                    isFirst = false;
                }
            }
            printf("}");
        }
    }

    printf("\n--------------------------------");

    for (int i = 0; i < 256; i++) {
        if (is_NT[i]) {
            printf("\nFollow(");
            print_symbol(i);
            printf(") = {");
            bool isFirst = true;
            for (int j = 0; j < 256; j++) {
                if (follow_set[i][j]) {
                    if (!isFirst) {
                        printf(", ");
                    }
                    printf("'");
                    print_symbol(j);
                    printf("'");
                    isFirst = false;
                }
            }
            printf("}");
        }
    }

    printf("\n--------------------------------");

    calc_select();
    for (int i = 0; i < prod_count; i++) {
        printf("\nSelect(");
        print_symbol((unsigned char)prods[i].left);
        printf("->");
        for (int j = 0; prods[i].right[j] != '\0'; j++) {
            print_symbol((unsigned char)prods[i].right[j]);
        }
        printf(") = {");
        bool isFirst = true;
        for (int c = 0; c < 256; c++) {
            if (select_set[i][c]) {
                if (!isFirst) {
                    printf(", ");
                }
                printf("'");
                print_symbol(c);
                printf("'");
                isFirst = false;
            }
        }
        printf("}");
    }

    printf("\n------------------------------------------------------");

    build_table();
    print_table();

    printf("\n------------------------------------------------------");

    analyze("i+i*i#");

    printf("\n------------------------------------------------------");
}
