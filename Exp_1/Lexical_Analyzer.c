#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

char *keywords[] = {"auto", "break", "case", "char", "const", "continue", "default", 
                    "do", "double", "else", "enum", "extern", "float", "for", "goto", 
                    "if", "int", "long", "register", "return", "short", "signed", "sizeof", 
                    "static", "struct", "switch", "typedef", "union", "unsigned", "void", 
                    "volatile", "while"};

char *delimiters = "\"\'[]{}();,:|&"; // 转义字符反斜杠, 用字符串比较方便, 可直接用strchr

// char delimiters[] = {'\\', '\'', '[', ']', '{', '}', '(', ')', ';', ',', ':', '|', '&'}; // 转义字符反斜杠

char *operators = "+-*/><=";

// char operators[] = {'+', '-', '*', '/', '>', '<', '='};

char id_table[100][50]; // 标识符表(最多100标识符, 长度50)
int id_count = 0; // 记录有多少标识符

enum State // 状态码, 实际上表示的是数字
{
    START, // 0 开始状态
    WORD, // 1 关键字或标识符状态
    NUM, // 2 常数状态
    DONE // 3 完成状态
};

enum Type
{
    KEYWORD, // 0 关键字
    IDENTIFIER, // 1 标识符
    OPERATOR, // 2 运算符
    CONSTANT, // 3 常数
    DELIMITER, // 4 界符
    END // 5 终止
};

typedef struct {
    int type; // 类别码(对应上面Type)
    char text[100]; // 单词的字符串内容
    int index;      // 如果是关键字, 则为在关键字表中的索引; 如果是标识符, 则为标识符表里的索引
} Token; // 一个单词的结构体, getToken返回这个结构体

Token getToken(FILE *source) {
    // char token[20]; // 存放要读取的单词
    int index = 0; // 拼接字符串需要的索引
    int dot_count = 0; // 记录小数点个数
    Token token; // 返回信息
    int state = START; // 初态为开始态
    int final_state = -1; // 记录最终的状态, 方便后续处理

    while (state != DONE) { // 状态机, 用来读取一个单词
        int c = fgetc(source);
        if (c == EOF) {
            if (state == START) { // 只有读一个新词的时候, 读到EOF才停止
                token.type = -1;
                return token;
            } else { // 如果拼装单词时遇到EOF, 就给这个符号变成换行符(下面的switch会跳过)
                c = '\n';
                ungetc(c, source);
            }
        }
        char *chr_ptr; // 找运算符或界符的下标用, 存的是符号在符号表中的地址
        switch (state) {
            case START:
                if (isalpha(c) || c == '_') { // 开头是字母或者下划线, 进入标识符或字符串状态
                    token.text[index++] = c;
                    state = WORD;
                } else if (isdigit(c)) { // 开头是数字就进入数字状态
                    token.text[index++] = c;
                    state = NUM;
                } else if ((chr_ptr = strchr(delimiters, c)) != NULL) { // strchr用来查询字符串里是否有某个单词, 返回指向该字符的指针
                    token.text[index++] = c; // 是界符
                    token.text[index++] = '\0';
                    token.type = DELIMITER;
                    token.index = chr_ptr - delimiters; // char占用1字节, 地址-地址得到的就是索引
                    state = DONE;
                } else if ((chr_ptr = strchr(operators, c)) != NULL) { // 在运算符表里找
                    token.text[index++] = c;
                    // char next_c = fgetc(source); // 看下一个字符, 判断二元运算符
                    // if (next_c == '=' || (c == '+' && next_c == '+') ||  (c == '-' && next_c == '-')) { // 后面是=或++或--就是二元
                    //     token.text[index++] = next_c;
                    // } else {
                    //     ungetc(next_c, source); // 否则退回
                    // }
                    token.text[index++] = '\0';
                    token.type = OPERATOR;
                    token.index = chr_ptr - operators;
                    state = DONE;
                } else if (c == ' ' || c == '\n' || c == '\t' || c == '\r') { // 忽略空白符
                } else {
                    printf("错误: 发现非法字符'%c'\n", c);
                }
                break;
            case WORD:
                if (isalnum(c) || c == '_') { // 标识符和关键字状态下, 中间可以出现数字
                    token.text[index++] = c;
                } else {
                    ungetc(c, source); // 如果遇到了不是数字, 字母或字符串, 那就回退一个字符到文件流
                    token.text[index] = '\0';  // 结尾加上结束符
                    final_state = WORD;
                    state = DONE; // 读完一个单词, 退出自动机开始分析
                }
                break;
            case NUM:
                if (isdigit(c)) { // 数字状态继续读到数字或小数点就放到数组
                    token.text[index++] = c;
                } else if (c == '.') {
                    dot_count++;
                    token.text[index++] = c;
                } else {
                    if (dot_count > 1) {
                        printf("错误: 常数'%s'含有多个小数点\n", token.text);
                    }
                    ungetc(c, source); // 如果不是数字就回退
                    token.text[index] = '\0'; // 添加结束符
                    token.type = CONSTANT;
                    final_state = NUM;
                    state = DONE; // 这个常数就读完了, 退出自动机
                } 
                break;
        }
    }
    if (final_state == WORD) { // 如果是关键字或标识符
        int found = 0;
        int i = 0;
        for (; i < 32; i++) { // 查关键字表里有没有
            if (strcmp(keywords[i], token.text) == 0) {
                found = 1;
                break;
            }
        }
        if (found) { // 是关键字
            token.type = KEYWORD; // 把这个单词结构体里type设为KEYWORD
            token.index = i; // index设为在关键字表中的位置
        } else { // 是标识符
            token.type = IDENTIFIER; // type设为标识符
            i = 0;
            for (; i < id_count; i++) { // 在标识符表里面找(去重)
                if (strcmp(id_table[i], token.text) == 0) {
                    found = 1;
                    break; // 找到退出
                }
            }

            if (!found) { // 如果没找到, 就向标识符表中添加
                strcpy(id_table[id_count], token.text);
                token.index = id_count; // index等于标识符在标识符表中的位置
                id_count++;
            } else {
                token.index = i; // 如果在标识符表里, 就直接把他在标识符表里的位置赋给index
            }
        }
    }
    return token;
}

int main() {
    FILE *source = fopen("source.txt", "r");
    if (source == NULL) {
        printf("文件不存在\n");
        return 1;
    }
    FILE *id = fopen("id.txt", "w");
    if (id == NULL) {
        printf("文件创建失败\n");
        return 1;
    }
    FILE *result = fopen("result.txt", "w");
    if (result == NULL) {
        printf("文件创建失败\n");
        return 1;
    }
    while (1) {
        Token current_token = getToken(source);
        
        if (current_token.type == -1) {
            break;
        }
        
        if (current_token.type == CONSTANT) { // 关键字CONSTANT, 写入result.txt(只有常数是二元式, 单拿出来)
            fprintf(result, "(%d, %s)\n", CONSTANT, current_token.text); // 格式(类别码, 该常数)
        } else { // 其他都是三元组, 写入result.txt
            fprintf(result, "(%d, %s, %d)\n", current_token.type, current_token.text, current_token.index);
        } // 格式(类别码, 内容, 在表中索引)

        printf("Type: %d ", current_token.type);
        printf("%s\n", current_token.text);
        printf("\n");
    }

    for (int i = 0; i < id_count; i++) { // 标识符写入id.txt
        fprintf(id, "%s\n", id_table[i]);
    }

    fclose(source);
    fclose(id);
    fclose(result);
    return 0;
    /*char temp;
    while (!feof(source)) {
        temp = fgetc(source);
        printf("%c", temp);
    }
    while ((temp = fgetc(source)) != EOF) {
        printf("%c", temp);
    }
    for (int i = 0; i < (sizeof(keywords) / sizeof(keywords[0])); i++) {
        printf("%d: ", i + 1);
        printf("%s\n", keywords[i]);
    }
    for (int i = 0; i < (sizeof(delimiters) / sizeof(delimiters[0])); i++) {
        printf("%d: ", i + 1);
        printf("%s\n", delimiters[i]);
    }
    for (int i = 0; i < (sizeof(operators) / sizeof(operators[0])); i++) {
        printf("%d: ", i + 1);
        printf("%s\n", operators[i]);
    } */
}