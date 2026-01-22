#include<iostream>
#include<cstdlib>
#include<ctime>
#include<cmath>
#include<string>
#include <algorithm>  
#include <iterator>
#include <limits>
#include<iomanip>
using namespace std;

void displayWelcomeScreen(){
    cout << "               24点游戏             " << endl;
    cout << "========================================" << endl;
    cout << "目标：1.使用 + - * / 让4个数字等于24；" << endl;
    cout << "      2.每个数字必须使用且只能使用一次。" << endl;
    cout << "\n============ 游戏命令帮助栏 ============" << endl;
    cout << "begin       - 开始新游戏" << endl;
    cout << "直接输入算式进行计算（如 5+3 、13*2）" << endl;
    cout << "hint        - 获取提示（最多3次）" << endl;
    cout << "answer      - 显示所有答案" << endl;
    cout << "status      - 查看当前状态" << endl;
    cout << "restart     - 重新开始当前游戏" << endl;
    cout << "help        - 显示帮助信息" << endl;
    cout << "exit        - 退出游戏" << endl;
    cout << "========================================" << endl;
}
void clearScreen(){
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}
//保存所有不重复解法的步骤及个数
struct Solution {
    bool hasSolution;
    string allAnswer[500];
    int answerCount;
    struct UniqueSolution {
        string expression;
        string steps[3];
    };
    UniqueSolution uniqueSolutions[80];
    int uniqueCount;
};
//用于追踪游戏当前状态
struct gameState {
    bool isActive = false;
    bool isWon = false;
    double numbers[4];
    double initialNumbers[4];
    string expressions[4];
    int remainingNumbers = 4;
    int hintCount = 0;
    int step = 0;
    string historySteps[3];
    Solution allSolutions;
};
//判断最终结果与24是否相等
bool isEqual(double a, double b) {
    return (fabs(a - b) < 1e-6);
}
//四则运算计算器
double calculate(double a, char op, double b) {
    if (op == '+')
        return a + b;
    else if (op == '-')
        return a - b;
    else if (op == '*')
        return a * b;
    else if (op == '/' && fabs(b) > 1e-6)
        return a / b;
    if (op == '/' && fabs(b) < 1e-6)//排除除零错误
        return 9999999;
    return 0;
}
/*用于检查当前数组是否能算出24。
因为在一些场景中（如检验生成的随机数是否合理、判断用户当前状态是否有解）时，无需搜索和保存
所有解法，只需判断是否有解。调用searchSolutions会造成不必要的开销，因此编写此函数，找到一个解就返回true*/
bool solutionexist(double nums[], int count) {
    //如果只剩一个数，直接判断是否与24相等
    if (count == 1) {
        return isEqual(nums[0], 24);
    }
    //如果还有多个数，构建隐式二叉树遍历解法，用函数递归将多个数运算得到一个数
    for (int i = 0;i < count;i++) {
        for (int j = 0;j < count;j++) {
            if (i == j) continue;
            char op[] = { '+','-','*','/' };
            for (int k = 0;k < 4;k++) {
                double result = calculate(nums[i], op[k], nums[j]);
                if (result == 9999999) continue;
                double newnums[4] = { 0 };
                int index = 0;
                for (int m = 0;m < count;m++) {
                    if (m != i && m != j) {
                        newnums[index] = nums[m];
                        index++;
                    }
                }
                newnums[index] = result;
                if (solutionexist(newnums, count - 1))
                    return true;
            }
        }
    }
    return false;
}
//随机数生成器
void generateNumbers(double nums[]) {
    for (int i = 0;i < 4;i++)
        nums[i] = 1 + rand() % 13;
    if (!solutionexist(nums, 4))
        generateNumbers(nums);
}
//用于标准化表达式（去掉最外层包围的括号），为后续去重做准备
string removeOuterParentheses(const string& expr) {
    //先判断式子两侧是否有“（”、“）”，若没有，无需标准化直接return
    if (expr[0] == '(' && expr[expr.length() - 1] == ')') {
        int count = 0;
        //若有，检查这对括号是否是最外层括号。若中途提前闭合，则不是；若最后才闭合，则是，需要去掉。
        //如：(2+4)*(2*2),虽然式子两侧有括号，但括号中途闭合，不应去掉。
        for (int i = 0; i < expr.length(); i++) {
            if (expr[i] == '(') count++;
            else if (expr[i] == ')') count--;
            if (count == 0 && i != expr.length() - 1) {
                return expr;
            }
        }
        return expr.substr(1, expr.length() - 2);
    }
    return expr;
}
//提取主运算符（指整个式子当中最后一步计算的符号），为提取左右两部分和检查交换律做准备
char getMainOperator(string expr) {
    expr = removeOuterParentheses(expr);
    int parenCount = 0;

    for (int i = 0; i < expr.length(); i++) {
        if (expr[i] == ')') parenCount++;
        else if (expr[i] == '(') parenCount--;
        else if (parenCount == 0 && (expr[i] == '+' || expr[i] == '-' || expr[i] == '*' || expr[i] == '/')) {
            return expr[i];
        }
    }
    return ' ';
}
//讲式子分为左右两部分（以主运算符为分界），为验证交换律做准备
void splitExpr(string expr, string& leftPart, string& rightPart) {
    expr = removeOuterParentheses(expr);
    char mainOp = getMainOperator(expr);
    if (mainOp == ' ') {
        leftPart = expr;
        rightPart = "";
        return;
    }
    int parenCount = 0;
    int opPosition = -1;
    for (int i = expr.length() - 1; i >= 0; i--) {
        if (expr[i] == ')') parenCount++;
        else if (expr[i] == '(') parenCount--;
        else if (parenCount == 0 && expr[i] == mainOp) {
            opPosition = i;
            break;
        }
    }
    if (opPosition != -1) {
        leftPart = expr.substr(0, opPosition);
        rightPart = expr.substr(opPosition + 1);
    }
    else {
        leftPart = expr;
        rightPart = "";
    }
}
//验证交换律（主运算符为+或*时），实现去重目的
bool areExprEqual(string expr1, string expr2) {
    if (expr1 == expr2)
        return true;

    char op1 = getMainOperator(expr1);
    char op2 = getMainOperator(expr2);
    if (op1 != op2)
        return false;
    else if (op1 == ' ' && op2 == ' ')
        return expr1 == expr2;
    else {
        string left1, left2, right1, right2;
        splitExpr(expr1, left1, right1);
        splitExpr(expr2, left2, right2);
        if (op1 == '+' || op1 == '*') {
            bool directEqual = areExprEqual(left1, left2) && areExprEqual(right1, right2);
            bool swapEqual = areExprEqual(left1, right2) && areExprEqual(right1, left2);
            return directEqual || swapEqual;
        }
        return areExprEqual(left1, left2) && areExprEqual(right1, right2);
    }
}
//验证当前解法是否与已有解法重复，若不重复则存入uniqueSolutions
bool isRedundant(string expr, Solution& solution) {
    for (int i = 0;i < solution.uniqueCount;i++) {
        if (areExprEqual(expr, solution.uniqueSolutions[i].expression))
            return true;
    }
    return false;
}
//将数字转化成字符串，拼接最终表达式，作为答案显示
string numToString(double num) {
    if (fabs(num - floor(num)) < 1e-6)
        return to_string((int)num);
    else {
        string str = to_string(num);
        str.erase(str.find_last_not_of('0') + 1, string::npos);
        if (str.back() == '.' && (!str.empty()))
            str.pop_back();
        return str;
    }
}
//核心搜索函数，实现搜索全部非重复解，并保存每个解法的三个步骤（用以提示用户）
void searchSolutions(double nums[], string exprs[], int count, string currentSteps[], Solution& solution) {
    if (count == 1) {//数组内只有一个数时，先判断是不是正确算出24
        if (isEqual(nums[0], 24)) {
            //若是，调用去重函数。若不重复，将其输入解法集合
            if (solution.answerCount < 500) {
                solution.allAnswer[solution.answerCount] = exprs[0];
                solution.answerCount++;
            }
            if (!isRedundant(exprs[0], solution) && solution.uniqueCount < 80) {
                solution.uniqueSolutions[solution.uniqueCount].expression = exprs[0];
                for (int i = 0;i < 3;i++)
                    solution.uniqueSolutions[solution.uniqueCount].steps[i] = currentSteps[i];
                solution.uniqueCount++;
                solution.hasSolution = true;
            }
        }
        return;
    }
    for (int i = 0;i < count;i++) {//遍历运算组合
        for (int j = 0;j < count;j++) {
            if (i == j) continue;
            char ops[] = { '+','-','*','/' };
            for (int k = 0;k < 4;k++) {
                char op = ops[k];
                double result = calculate(nums[i], op, nums[j]);
                if (result == 9999999) continue;
                string newExpr;
                if (op == '+' || op == '*') {
                    if (exprs[i] >= exprs[j])
                        newExpr = "(" + exprs[j] + op + exprs[i] + ")";
                    else
                        newExpr = "(" + exprs[i] + op + exprs[j] + ")";
                }
                else
                    newExpr = "(" + exprs[i] + op + exprs[j] + ")";

                double newNums[4] = { 0 };
                string newExprs[4];
                int newIndex = 0;
                for (int m = 0;m < count;m++) {
                    if (m != i && m != j) {
                        newNums[newIndex] = nums[m];
                        newExprs[newIndex] = exprs[m];
                        newIndex++;
                    }
                }
                newNums[newIndex] = result;
                newExprs[newIndex] = newExpr;

                string number1 = numToString(nums[i]);
                string number2 = numToString(nums[j]);
                if (nums[j] < 0)
                    number2 = "(" + number2 + ")";
                currentSteps[4 - count] = number1 + op + number2;
                searchSolutions(newNums, newExprs, newIndex + 1, currentSteps, solution);
                //每次数组中减少一个数字，再次调用、实现函数递归
            }
        }
    }
}
// 检查当前状态是否有解
bool checkCurrentState(gameState& game) {
    // 如果已经是最后一步，直接判断是否等于24
    if (game.remainingNumbers == 1) {
        return isEqual(game.numbers[0], 24);
    }
    // 否则检查当前状态是否有解
    return solutionexist(game.numbers, game.remainingNumbers);
}
// 查找当前状态的下一步提示
void findCurrentHints(gameState& game, string hints[], int& hintCount, int maxHints) {
    hintCount = 0;
    // 如果当前状态无解，直接返回
    if (!checkCurrentState(game)) {
        return;
    }
    // 遍历所有可能的运算
    for (int i = 0; i < game.remainingNumbers; i++) {
        for (int j = 0; j < game.remainingNumbers; j++) {
            if (i == j) continue;

            char ops[] = { '+','-','*','/' };
            for (int k = 0; k < 4; k++) {
                char op = ops[k];
                double result = calculate(game.numbers[i], op, game.numbers[j]);
                if (result == 9999999) continue;  // 除零错误
                // 构建新的数字数组
                double newNums[4] = { 0 };
                int newIndex = 0;
                for (int m = 0; m < game.remainingNumbers; m++) {
                    if (m != i && m != j) {
                        newNums[newIndex] = game.numbers[m];
                        newIndex++;
                    }
                }
                newNums[newIndex] = result;
                // 检查新状态是否有解
                if (solutionexist(newNums, newIndex + 1)) {
                    // 去重：检查这个提示是否已经存在
                    string hint = numToString(game.numbers[i]) + op + numToString(game.numbers[j]);
                    // 对于加法和乘法，检查交换律的重复
                    if (op == '+' || op == '*') {
                        string hintSwapped = numToString(game.numbers[j]) + op + numToString(game.numbers[i]);
                        bool exists = false;
                        for (int n = 0; n < hintCount; n++) {
                            if (hints[n] == hint || hints[n] == hintSwapped) {
                                exists = true;
                                break;
                            }
                        }
                        if (!exists && hintCount < maxHints) {
                            hints[hintCount++] = hint;
                        }
                    }
                    else {
                        bool exists = false;
                        for (int n = 0; n < hintCount; n++) {
                            if (hints[n] == hint) {
                                exists = true;
                                break;
                            }
                        }
                        if (!exists && hintCount < maxHints) {
                            hints[hintCount++] = hint;
                        }
                    }
                }
            }
        }
    }
}

void startNewGame(gameState& game) {
    clearScreen();
    displayWelcomeScreen();//开始新游戏时，把上一次游戏相关内容清屏，再次展示欢迎和引导界面
    game.isActive = true;
    game.isWon = false;
    game.remainingNumbers = 4;
    game.hintCount = 0;
    game.step = 0;//相关数据初始化
    generateNumbers(game.numbers);
    for (int i = 0;i < 4;i++) {
        game.expressions[i] = numToString(game.numbers[i]);
    }
    for (int i = 0;i < 4;i++) {
        game.initialNumbers[i] = game.numbers[i];
        game.expressions[i] = numToString(game.numbers[i]);
    }
    game.allSolutions.hasSolution = false;
    game.allSolutions.answerCount = 0;
    game.allSolutions.uniqueCount = 0;

    string currentSteps[3];
    searchSolutions(game.numbers, game.expressions, 4, currentSteps, game.allSolutions);

    cout << "\n新游戏开始！" << endl;
    cout << "生成的随机数为：";
    for (int i = 0; i < 4; i++) {
        cout << game.numbers[i] << "  ";
    }
    cout << endl;
    cout << "输入 'hint' 获取提示，直接输入算式进行计算（如 5+3）" << endl;
    cout << endl;
}

void displayCurrentNumbers(gameState& game) {
    if (game.isActive == false) {//处理错误指令
        cout << "游戏尚未开始，请输入'begin'来开始新游戏..." << endl;
        return;
    }
    cout << "目前可用的数字：";
    for (int i = 0; i < game.remainingNumbers; i++) {
        cout << game.numbers[i] << "  ";
    }
    cout << endl;
    cout << endl;
}

bool calculateAndCheck(gameState& game, double n1, char op, double n2) {
    cout << endl;
    if (op != '+' && op != '-' && op != '*' && op != '/') {//处理错误指令
        cout << "输入有误，运算符仅能为'+'，'-','*','/'之一..." << endl;
        return false;
    }
    //检查用户使用的数字是否在可用范围之内
    bool check1 = false, check2 = false;
    int index1 = -1, index2 = -1;

    for (int i = 0;i < game.remainingNumbers;i++) {
        if (isEqual(game.numbers[i], n1) && !check1) {
            check1 = true;
            index1 = i;
        }
        if (isEqual(game.numbers[i], n2) && !check2 && i != index1) {
            check2 = true;
            index2 = i;
        }
    }
    //错误指令处理
    if (!check1 || !check2) {
        cout << "错误：输入的数字不在可用范围内！请从现有可用数字当中选择。" << endl;
        cout << endl;
        return false;
    }

    double result = calculate(n1, op, n2);
    if (result == 9999999) {
        cout << "计算错误，分母不能为0！..." << endl;
        return false;
    }

    string step1 = numToString(n1) + " " + op + " " + numToString(n2) + " = " + numToString(result);

    // 记录历史步骤
    if (game.step < 3) {
        game.historySteps[game.step] = step1;
    }

    game.step++;

    string expr1 = game.expressions[index1];
    string expr2 = game.expressions[index2];
    if (n1 < 0) expr1 = "(" + expr1 + ")";
    if (n2 < 0) expr2 = "(" + expr2 + ")";

    string newExpr;
    if (op == '+' || op == '*') {
        if (expr1 >= expr2) {
            newExpr = "(" + expr2 + op + expr1 + ")";
        }
        else {
            newExpr = "(" + expr1 + op + expr2 + ")";
        }
    }
    else {
        newExpr = "(" + expr1 + op + expr2 + ")";
    }

    double newNumbers[4];
    string newExprs[4];
    int newIndex = 0;

    for (int i = 0; i < game.remainingNumbers; i++) {
        if (i != index1 && i != index2) {
            newNumbers[newIndex] = game.numbers[i];
            newExprs[newIndex] = game.expressions[i];
            newIndex++;
        }
    }

    newNumbers[newIndex] = result;
    newExprs[newIndex] = newExpr;

    game.remainingNumbers = newIndex + 1;
    for (int i = 0; i < game.remainingNumbers; i++) {
        game.numbers[i] = newNumbers[i];
        game.expressions[i] = newExprs[i];
    }
    // 显示用户计算步骤，使游玩过程更直观
    cout << "第" << game.step << "步计算: " << step1 << endl;

    if (game.remainingNumbers == 1) {
        if (isEqual(game.numbers[0], 24)) {
            game.isWon = true;
            game.isActive = false;
            cout << "恭喜获胜！最终表达式：" << game.expressions[0] << endl;
            cout << "你可以输入‘begin’开始新游戏，或‘exit’结束游玩。" << endl;
            cout << endl;
        }
        else {
            game.isWon = false;
            game.isActive = false;
            cout << "很遗憾你失败了。最终你得到了结果是：" << numToString(game.numbers[0]) << ",不是24." << endl;
            cout << "你可以输入‘restart’再尝试一次，或‘begin’开始新游戏，或‘exit’结束游玩。" << endl;
            cout << endl;
        }
    }
    else {
        // 显示当前可用数字
        displayCurrentNumbers(game);
    }

    return true;
}
// 解析用户输入的算式
bool parseAndCalculate(string input, gameState& game) {
    size_t opPos = string::npos;
    char op = '\0';
    for (size_t i = 0; i < input.length(); i++) {
        if (input[i] == '+' || input[i] == '-' || input[i] == '*' || input[i] == '/') {
            // 检查是否是负数的情况
            if (i == 0 && input[i] == '-') {
                // 继续找下一个运算符
                continue;
            }
            opPos = i;
            op = input[i];
            break;
        }
    }
    if (opPos == string::npos || opPos == 0 || opPos == input.length() - 1) {
        cout << endl;
        cout << "输入格式错误！请仔细阅读命令栏，输入正确指令。" << endl;
        cout << endl;
        return false;
    }
    // 提取两个数字
    string num1Str = input.substr(0, opPos);
    string num2Str = input.substr(opPos + 1);
    double num1, num2;
    try {
        num1 = stod(num1Str);
        num2 = stod(num2Str);
    }
    catch (...) {
        cout << endl;
        cout << "输入格式错误！请仔细阅读命令栏，输入正确指令。" << endl;
        cout << endl;
        return false;
    }
    // 进行计算
    return calculateAndCheck(game, num1, op, num2);
}

void getHint(gameState& game) {
    cout << endl;
    if (game.isActive == false) {
        cout << "游戏尚未开始，请先开始游戏，输入'begin'以开始..." << endl;
        cout << endl;
        return;
    }

    if (game.isWon == true) {
        cout << "游戏已经胜利，输入'begin'以开始..." << endl;
        cout << endl;
        return;
    }

    if (game.hintCount >= 3) {
        cout << "提示次数已用完！" << endl;
        return;
    }
    game.hintCount++;
    // 检查当前状态是否有解
    if (!checkCurrentState(game)) {
        cout << "当前状态无解！你可能已经走错了。" << endl;
        cout << "建议：输入 'restart' 重新开始当前游戏，或输入 'begin' 开始新游戏。" << endl;
        cout << endl;
        game.hintCount--;  // 若无解，这次不算提示次数
        return;
    }
    // 第一步提示：直接从所有解法中提取第一步
    if (game.step == 0) {
        string firstSteps[80];
        int firstStepCount = 0;
        // 收集所有不重复的第一步
        for (int i = 0; i < game.allSolutions.uniqueCount; i++) {
            string step = game.allSolutions.uniqueSolutions[i].steps[0];
            // 去重
            bool exists = false;
            for (int j = 0; j < firstStepCount; j++) {
                if (firstSteps[j] == step) {
                    exists = true;
                    break;
                }
            }

            if (!exists && firstStepCount < 80) {
                firstSteps[firstStepCount++] = step;
            }
        }
        cout << "第 " << game.hintCount << " 次提示（所有可能的下一步）：" << endl;
        for (int i = 0; i < min(5, firstStepCount); i++) {
            cout << "  " << (i + 1) << ". " << firstSteps[i] << endl;
        }
    }
    // 第二步和第三步提示：基于当前状态计算
    else {
        string hints[20];
        int hintCount = 0;
        // 查找当前状态的下一步提示
        findCurrentHints(game, hints, hintCount, 20);
        if (hintCount == 0) {
            cout << "当前状态无解，很遗憾你无法得到正确答案。" << endl;
            cout << "你可以输入 'restart' 重新开始当前游戏，或输入 'begin' 开始新游戏。" << endl;
            game.hintCount--;  // 这次不算提示次数
            return;
        }
        cout << "第 " << game.hintCount << " 次提示（当前可能的下一步）：" << endl;
        for (int i = 0; i < min(5, hintCount); i++) {
            cout << "  " << (i + 1) << ". " << hints[i] << endl;
        }
    }
    cout << "剩余提示次数：" << (2 - game.step) << endl;
    cout << endl;
}

void displayAnswer(gameState& game) {
    if (!game.isActive) {//处理错误指令
        cout << endl<<"没有进行中的游戏！请先输入begin开始游戏。";
        cout << endl;
        cout << endl;
        return;
    }
    cout << endl<<"==========所有可能解法==========" << endl;
    cout << "共找到 " << game.allSolutions.uniqueCount << " 种不同解法:" ;
    for (int i = 0; i < game.allSolutions.uniqueCount; i++) {
        cout << "\n解法 " << (i + 1) << "：" << endl;
        cout << "表达式：" << game.allSolutions.uniqueSolutions[i].expression ;
    }
    cout << endl;
    cout << endl;
}

void restartTheGame(gameState& game) {
    clearScreen();  //重启游戏，将上次游戏内容清屏，并展示欢迎和引导界面
    displayWelcomeScreen();
    cout << endl;
    if (!game.isActive) {
        cout << "没有进行中的游戏！" << endl;
        cout << endl;
        return;
    }
    game.isWon = false;
    game.remainingNumbers = 4;
    game.hintCount = 0;
    game.step = 0;
    // 重新使用原来的数字
    for (int j = 0; j < 4; j++) {
        game .numbers[j] = game.initialNumbers[j];
        game .expressions[j] = numToString(game.numbers[j]);
    }
    cout << "游戏已重启！" << endl;
    displayCurrentNumbers(game);
}

void showHelp() {//命令帮助栏
    cout << "\n========= 游戏命令帮助 =========" << endl;
    cout << "begin       - 开始新游戏" << endl;
    cout << "直接输入算式进行计算（如 5+3 或 13*2）" << endl;
    cout << "hint        - 获取提示（最多3次）" << endl;
    cout << "answer      - 显示所有答案" << endl;
    cout << "status      - 查看当前状态" << endl;
    cout << "restart     - 重新开始当前游戏" << endl;
    cout << "help        - 显示帮助信息" << endl;
    cout << "exit        - 退出游戏" << endl;
    cout << "================================" << endl;
}

void menu() {//将前端函数组织在一起，正确处理用户指令并给出响应
    gameState game;
    srand(time(0));
    string input;
    cout << "输入 'help' 查看命令列表" << endl;
    cout << endl;
    while (1) {
        cout << "> ";
        getline(cin, input);
        // 检查是否是命令
        if (input == "begin") {
            startNewGame(game);
        }
        else if (input == "status") {
            displayCurrentNumbers(game);
        }
        else if (input == "hint") {
            getHint(game);
        }
        else if (input == "answer") {
            displayAnswer(game);
        }
        else if (input == "restart") {
            restartTheGame(game);
        }
        else if (input == "help") {
            showHelp();
        }
        else if (input == "exit") {
            cout << endl;
            cout << "感谢游玩，再见！" << endl;
            break;
        }
        else if (!input.empty()) {
            // 不是命令，尝试解析为算式
            if (game.isActive && !game.isWon) {
                parseAndCalculate(input, game);
            }
            else if (!game.isActive) {
                cout << "游戏尚未开始，请输入'begin'来开始新游戏..." << endl;
            }
            else if (game.isWon) {
                cout << "游戏已经结束，请输入'begin'开始新游戏..." << endl;
            }
        }
    }
}

int main() {
    displayWelcomeScreen();
    menu();
    return 0;
}