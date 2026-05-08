#include <fstream>
#include <iostream>
#include <clocale>
#include <string>
#include <vector>

using namespace std;

struct Token
{
    string text;
    string type;
    int line;
};

vector<Token> tokens;
vector<Token> wrongLexemes;
string fileName = "lexem.txt";
int pos = 0;
bool hasError = false;
int wrongLexemeCount = 0;

Token current()
{
    if (pos < tokens.size())
        return tokens[pos];

    return { "конец файла", "end", -1 };
}

void printWrongLexemes()
{
    if (wrongLexemeCount == 0)
    {
        cout << "Ошибочных лексем нет" << endl;
        return;
    }

    cout << "Всего неправильных лексем: " << wrongLexemeCount << endl;

    for (int i = 0; i < wrongLexemes.size(); i++)
    {
        cout << i + 1 << ") Лексема: " << wrongLexemes[i].text
             << ", строка: " << wrongLexemes[i].line << endl;
    }
}

void error(string message, string expected)
{
    if (hasError)
        return;

    Token token = current();
    cout << "Синтаксическая ошибка: " << message << endl;
    cout << "Ожидаемая лексема: " << expected << endl;
    cout << "Строка ожидаемой лексемы: " << token.line << endl;
    cout << "Ошибочная лексема: " << token.text << endl;
    cout << "Строка ошибочной лексемы: " << token.line << endl;
    printWrongLexemes();
    hasError = true;
}

bool isIdentifier()
{
    return current().type == "identifier";
}

bool isConst()
{
    return current().type == "digit";
}

bool isBinOperation()
{
    string text = current().text;
    return text == "-" || text == "+" || text == "*" || text == "/";
}

bool accept(string text)
{
    if (current().text == text)
    {
        pos++;
        return true;
    }

    return false;
}

void need(string text)
{
    if (!accept(text))
        error("ожидалось '" + text + "'", text);
}

void operand();
void expression();

void subExpression()
{
    if (hasError)
        return;

    if (accept("-"))
    {
        subExpression();
        return;
    }

    if (accept("("))
    {
        expression();
        need(")");
        return;
    }

    operand();
}

void expression()
{
    if (hasError)
        return;

    if (accept("-"))
        subExpression();
    else
        subExpression();

    while (!hasError && isBinOperation())
    {
        pos++;
        subExpression();
    }
}

void operand()
{
    if (hasError)
        return;

    if (isIdentifier() || isConst())
    {
        pos++;
        return;
    }

    if (current().type == "wrong-lexem")
        error("недопустимая лексема", "идентификатор или константа");
    else
        error("ожидался идентификатор, константа или выражение в скобках", "идентификатор, константа или '('");
}

void assignment()
{
    if (hasError)
        return;

    if (!isIdentifier())
    {
        error("ожидался идентификатор в начале присваивания", "идентификатор");
        return;
    }

    pos++;
    need("=");
    expression();
    need(";");
}

void assignmentList()
{
    while (!hasError && current().text != "]" && current().type != "end")
        assignment();
}

void variableList()
{
    if (!isIdentifier())
    {
        error("ожидался идентификатор в списке переменных", "идентификатор");
        return;
    }

    pos++;

    while (!hasError && accept(","))
    {
        if (!isIdentifier())
        {
            error("после запятой ожидался идентификатор", "идентификатор");
            return;
        }

        pos++;
    }
}

void variableDeclaration()
{
    need("Var");
    variableList();
    need(";");
}

void calculationDescription()
{
    need("[");
    assignmentList();
    need("]");
}

void program()
{
    variableDeclaration();
    calculationDescription();

    if (!hasError && pos != tokens.size())
        error("лишние лексемы после конца программы", "конец программы");
}

bool readTokens()
{
    ifstream file(fileName);

    if (!file.is_open())
    {
        cout << "Не удалось открыть файл " << fileName << endl;
        return false;
    }

    Token token;
    while (file >> token.text >> token.type >> token.line)
    {
        if (tokens.empty() && token.text.size() >= 3 &&
            token.text[0] == char(239) &&
            token.text[1] == char(187) &&
            token.text[2] == char(191))
        {
            token.text = token.text.substr(3);
        }

        tokens.push_back(token);

        if (token.type == "wrong-lexem")
        {
            wrongLexemeCount++;
            wrongLexemes.push_back(token);
        }
    }

    if (tokens.empty())
    {
        cout << "Файл lexem.txt пустой" << endl;
        return false;
    }

    return true;
}

int main()
{
    setlocale(LC_ALL, "Russian");

    if (!readTokens())
        return 1;

    program();

    if (!hasError)
    {
        cout << "Синтаксический анализ завершен успешно" << endl;
        printWrongLexemes();
    }

    return 0;
}
