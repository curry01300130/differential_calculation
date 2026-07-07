#include <iostream>
#include <string>
#include <map>
#include <cctype>
#include <stdexcept>
#include <windows.h>
#include <cmath>

class Expression {
public:
    virtual ~Expression() {} 
    virtual void print() const = 0;       
    virtual Expression* diff() const = 0; 
    virtual Expression* clone() const = 0;
    virtual Expression* simplify() const = 0; 
    virtual double evaluate(const std::map<std::string, double>& env) const = 0;

    virtual bool isZero() const { return false; }
    virtual bool isOne() const { return false; }
    virtual bool isConstNode() const { return false; } 
    virtual std::string getSymbol() const { return ""; }
};

class Constant : public Expression {
private: 
    double value;
public:
    Constant(double val) : value(val) {}
    void print() const override { std::cout << value; }
    Expression* diff() const override { return new Constant(0); }
    Expression* clone() const override { return new Constant(value); }
    Expression* simplify() const override { return new Constant(value); }
    bool isZero() const override { return value == 0; }
    bool isOne() const override { return value == 1; }
    bool isConstNode() const override { return true; }
    double evaluate(const std::map<std::string, double>& env) const override { return value; }
};

class NamedConstant : public Expression {
private: 
    std::string name;
    double value;
public:
    NamedConstant(std::string n, double v) : name(n), value(v) {}
    void print() const override { std::cout << name; }
    Expression* diff() const override { return new Constant(0); }
    Expression* clone() const override { return new NamedConstant(name, value); }
    Expression* simplify() const override { return new NamedConstant(name, value); }
    bool isZero() const override { return value == 0; }
    bool isOne() const override { return value == 1; }
    bool isConstNode() const override { return true; }
    std::string getSymbol() const override { return name; }
    double evaluate(const std::map<std::string, double>& env) const override { return value; }
};

class Variable : public Expression {
private: 
    std::string name;
public:
    Variable(std::string n) : name(n) {}
    void print() const override { std::cout << name; }
    Expression* diff() const override { return new Constant(1); }
    Expression* clone() const override { return new Variable(name); }
    Expression* simplify() const override { return new Variable(name); }
    double evaluate(const std::map<std::string, double>& env) const override {
        if (env.find(name) != env.end()) return env.at(name);
        throw std::runtime_error("Variable not found: " + name);
    }
};

class Add : public Expression {
private: 
    Expression *left, *right;
public:
    Add(Expression* l, Expression* r) : left(l), right(r) {}
    ~Add() { delete left; delete right; }
    void print() const override { std::cout << "("; left->print(); std::cout << " + "; right->print(); std::cout << ")"; }
    Expression* diff() const override { return new Add(left->diff(), right->diff()); }
    Expression* clone() const override { return new Add(left->clone(), right->clone()); }
    Expression* simplify() const override {
        Expression* l = left->simplify(); Expression* r = right->simplify();
        if (l->isZero()) { delete l; return r; }
        if (r->isZero()) { delete r; return l; }
        return new Add(l, r);
    }
    double evaluate(const std::map<std::string, double>& env) const override { return left->evaluate(env) + right->evaluate(env); }
};

class Multiply : public Expression {
private: 
    Expression *left, *right;
public:
    Multiply(Expression* l, Expression* r) : left(l), right(r) {}
    ~Multiply() { delete left; delete right; }
    void print() const override { std::cout << "("; left->print(); std::cout << " * "; right->print(); std::cout << ")"; }
    Expression* clone() const override { return new Multiply(left->clone(), right->clone()); }
    Expression* diff() const override { return new Add(new Multiply(left->diff(), right->clone()), new Multiply(left->clone(), right->diff())); }
    Expression* simplify() const override {
        Expression* l = left->simplify(); Expression* r = right->simplify();
        if (l->isZero() || r->isZero()) { delete l; delete r; return new Constant(0); }
        if (l->isOne()) { delete l; return r; }
        if (r->isOne()) { delete r; return l; }
        return new Multiply(l, r);
    }
    double evaluate(const std::map<std::string, double>& env) const override { return left->evaluate(env) * right->evaluate(env); }
};

class Subtract : public Expression {
private: 
    Expression *left, *right;
public:
    Subtract(Expression* l, Expression* r) : left(l), right(r) {}
    ~Subtract() { delete left; delete right; }
    void print() const override { std::cout << "("; left->print(); std::cout << " - "; right->print(); std::cout << ")"; }
    Expression* diff() const override { return new Subtract(left->diff(), right->diff()); }
    Expression* clone() const override { return new Subtract(left->clone(), right->clone()); }
    Expression* simplify() const override {
        Expression* l = left->simplify(); Expression* r = right->simplify();
        if (r->isZero()) { delete r; return l; }
        if (l->isZero()) { delete l; return new Multiply(new Constant(-1), r); } 
        return new Subtract(l, r);
    }
    double evaluate(const std::map<std::string, double>& env) const override { return left->evaluate(env) - right->evaluate(env); }
};

class Power : public Expression {
private: 
    Expression *base, *exp;
public:
    Power(Expression* b, Expression* e) : base(b), exp(e) {}
    ~Power() { delete base; delete exp; }
    void print() const override { std::cout << "("; base->print(); std::cout << "^"; exp->print(); std::cout << ")"; }
    Expression* clone() const override { return new Power(base->clone(), exp->clone()); }
    Expression* diff() const override; 
    Expression* simplify() const override {
        Expression* b = base->simplify(); Expression* e = exp->simplify();
        if (e->isZero()) { delete b; delete e; return new Constant(1); }
        if (e->isOne()) { delete e; return b; }
        if (b->isZero()) { delete b; delete e; return new Constant(0); }
        if (b->isOne()) { delete b; delete e; return new Constant(1); }
        return new Power(b, e);
    }
    double evaluate(const std::map<std::string, double>& env) const override { return std::pow(base->evaluate(env), exp->evaluate(env)); }
};

class Divide : public Expression {
private: 
    Expression *left, *right;
public:
    Divide(Expression* l, Expression* r) : left(l), right(r) {}
    ~Divide() { delete left; delete right; }
    void print() const override { std::cout << "("; left->print(); std::cout << " / "; right->print(); std::cout << ")"; }
    Expression* clone() const override { return new Divide(left->clone(), right->clone()); }
    Expression* diff() const override {
        Expression* term1 = new Multiply(left->diff(), right->clone()); 
        Expression* term2 = new Multiply(left->clone(), right->diff()); 
        Expression* num = new Subtract(term1, term2);               
        Expression* den = new Power(right->clone(), new Constant(2)); 
        return new Divide(num, den);
    }
    Expression* simplify() const override {
        Expression* l = left->simplify(); Expression* r = right->simplify();
        if (l->isZero()) { delete l; delete r; return new Constant(0); } 
        if (r->isOne()) { delete r; return l; }                          
        return new Divide(l, r);
    }
    double evaluate(const std::map<std::string, double>& env) const override { return left->evaluate(env) / right->evaluate(env); }
};

class MathFunction : public Expression {
private: 
    std::string name; 
    Expression* arg;
public:
    MathFunction(std::string n, Expression* a) : name(n), arg(a) {}
    ~MathFunction() { delete arg; }
    
    void print() const override { std::cout << name << "("; arg->print(); std::cout << ")"; }
    Expression* clone() const override { return new MathFunction(name, arg->clone()); }
    Expression* simplify() const override { 
        Expression* a = arg->simplify();
        if (name == "ln" && a->getSymbol() == "e") {
            delete a; return new Constant(1);
        }
        return new MathFunction(name, a); 
    }

    Expression* diff() const override {
        Expression* u = arg->clone();
        Expression* du = arg->diff();
        Expression* res = nullptr;

        if (name == "exp") res = new MathFunction("exp", u); 
        else if (name == "ln") res = new Divide(new Constant(1), u);
        else if (name == "log") res = new Divide(new Constant(1), new Multiply(u, new MathFunction("ln", new Constant(10)))); 
        else if (name == "sin") res = new MathFunction("cos", u);
        else if (name == "cos") res = new Multiply(new Constant(-1), new MathFunction("sin", u));
        else if (name == "tan") res = new Power(new MathFunction("sec", u), new Constant(2));
        else if (name == "cot") res = new Multiply(new Constant(-1), new Power(new MathFunction("csc", u), new Constant(2)));
        else if (name == "sec") res = new Multiply(new MathFunction("sec", u), new MathFunction("tan", u->clone()));
        else if (name == "csc") res = new Multiply(new Constant(-1), new Multiply(new MathFunction("csc", u), new MathFunction("cot", u->clone())));
        else if (name == "sinh") res = new MathFunction("cosh", u);
        else if (name == "cosh") res = new MathFunction("sinh", u);
        else if (name == "tanh") res = new Power(new MathFunction("sech", u), new Constant(2));
        else if (name == "coth") res = new Multiply(new Constant(-1), new Power(new MathFunction("csch", u), new Constant(2)));
        else if (name == "sech") res = new Multiply(new Constant(-1), new Multiply(new MathFunction("sech", u), new MathFunction("tanh", u->clone())));
        else if (name == "csch") res = new Multiply(new Constant(-1), new Multiply(new MathFunction("csch", u), new MathFunction("coth", u->clone())));
        else if (name == "asin") res = new Power(new Subtract(new Constant(1), new Power(u, new Constant(2))), new Constant(-0.5));
        else if (name == "acos") res = new Multiply(new Constant(-1), new Power(new Subtract(new Constant(1), new Power(u, new Constant(2))), new Constant(-0.5)));
        else if (name == "atan") res = new Divide(new Constant(1), new Add(new Constant(1), new Power(u, new Constant(2))));
        else if (name == "acot") res = new Multiply(new Constant(-1), new Divide(new Constant(1), new Add(new Constant(1), new Power(u, new Constant(2)))));
        else if (name == "asec") res = new Divide(new Constant(1), new Multiply(u, new Power(new Subtract(new Power(u->clone(), new Constant(2)), new Constant(1)), new Constant(0.5))));
        else if (name == "acsc") res = new Multiply(new Constant(-1), new Divide(new Constant(1), new Multiply(u, new Power(new Subtract(new Power(u->clone(), new Constant(2)), new Constant(1)), new Constant(0.5)))));
        else if (name == "asinh") res = new Power(new Add(new Power(u, new Constant(2)), new Constant(1)), new Constant(-0.5));
        else if (name == "acosh") res = new Power(new Subtract(new Power(u, new Constant(2)), new Constant(1)), new Constant(-0.5));
        else if (name == "atanh" || name == "acoth") res = new Divide(new Constant(1), new Subtract(new Constant(1), new Power(u, new Constant(2))));
        else if (name == "asech") res = new Multiply(new Constant(-1), new Divide(new Constant(1), new Multiply(u, new Power(new Subtract(new Constant(1), new Power(u->clone(), new Constant(2))), new Constant(0.5)))));
        else if (name == "acsch") res = new Multiply(new Constant(-1), new Divide(new Constant(1), new Multiply(u, new Power(new Add(new Constant(1), new Power(u->clone(), new Constant(2))), new Constant(0.5)))));
        else {
            delete u; delete du; throw std::runtime_error("Unsupported function: " + name);
        }
        return new Multiply(res, du);
    }

    double evaluate(const std::map<std::string, double>& env) const override {
        double v = arg->evaluate(env);
        if (name == "exp") return std::exp(v);   if (name == "ln") return std::log(v);      if (name == "log") return std::log10(v);
        if (name == "sin") return std::sin(v);   if (name == "cos") return std::cos(v);     if (name == "tan") return std::tan(v);
        if (name == "cot") return 1.0/std::tan(v); if (name == "sec") return 1.0/std::cos(v); if (name == "csc") return 1.0/std::sin(v);
        if (name == "sinh") return std::sinh(v); if (name == "cosh") return std::cosh(v);   if (name == "tanh") return std::tanh(v);
        if (name == "coth") return 1.0/std::tanh(v); if (name == "sech") return 1.0/std::cosh(v); if (name == "csch") return 1.0/std::sinh(v);
        if (name == "asin") return std::asin(v); if (name == "acos") return std::acos(v);   if (name == "atan") return std::atan(v);
        if (name == "acot") return std::atan(1.0/v); if (name == "asec") return std::acos(1.0/v); if (name == "acsc") return std::asin(1.0/v);
        if (name == "asinh") return std::asinh(v); if (name == "acosh") return std::acosh(v); if (name == "atanh") return std::atanh(v);
        if (name == "acoth") return std::atanh(1.0/v); if (name == "asech") return std::acosh(1.0/v); if (name == "acsch") return std::asinh(1.0/v);
        throw std::runtime_error("Unsupported function evaluation: " + name);
    }
};

Expression* Power::diff() const {
    if (exp->isConstNode()) {
        double n = exp->evaluate({});
        return new Multiply(new Multiply(new Constant(n), new Power(base->clone(), new Constant(n - 1))), base->diff());
    } else {
        Expression* term1 = new Multiply(exp->diff(), new MathFunction("ln", base->clone())); 
        Expression* term2 = new Multiply(exp->clone(), new Divide(base->diff(), base->clone())); 
        return new Multiply(this->clone(), new Add(term1, term2));
    }
}

class Parser {
private:
    std::string input; size_t pos;

    void skipWhitespace() { while (pos < input.size() && std::isspace(input[pos])) pos++; }

    Expression* parseFactor() {
        skipWhitespace();
        if (pos >= input.size()) return new Constant(0);

        if (input[pos] == '-') {
            pos++;
            return new Multiply(new Constant(-1), parseFactor());
        }

        if (input[pos] == '(') {
            pos++; 
            Expression* e = parseExpr();
            skipWhitespace();
            if (pos < input.size() && input[pos] == ')') pos++; 
            return e;
        } 
        else if (std::isalpha(input[pos])) {
            std::string name = "";
            while (pos < input.size() && std::isalpha(input[pos])) name += input[pos++];
            
            if (name == "e") return new NamedConstant("e", 2.71828182845904523536);
            if (name == "pi") return new NamedConstant("pi", 3.14159265358979323846);

            skipWhitespace();
            if (pos < input.size() && input[pos] == '(') {
                pos++; 
                Expression* arg = parseExpr();
                skipWhitespace();
                if (pos < input.size() && input[pos] == ')') pos++; 
                else throw std::runtime_error("Missing closing parenthesis");

                if (name == "sqrt") return new Power(arg, new Constant(0.5));
                return new MathFunction(name, arg);
            }
            return new Variable(name);
        } 
        else if (std::isdigit(input[pos])) {
            std::string numStr = "";
            while (pos < input.size() && (std::isdigit(input[pos]) || input[pos] == '.')) numStr += input[pos++];
            return new Constant(std::stod(numStr));
        }
        throw std::runtime_error("Unexpected character");
    }

    Expression* parsePower() {
        Expression* left = parseFactor();
        while (true) {
            skipWhitespace();
            if (pos < input.size() && input[pos] == '^') { pos++; left = new Power(left, parseFactor()); } 
            else break;
        }
        return left;
    }

    Expression* parseTerm() {
        Expression* left = parsePower(); 
        while (true) {
            skipWhitespace();
            if (pos < input.size() && input[pos] == '*') { pos++; left = new Multiply(left, parsePower()); } 
            else if (pos < input.size() && input[pos] == '/') { pos++; left = new Divide(left, parsePower()); } 
            else break;
        }
        return left;
    }

public:
    Expression* parseExpr() {
        Expression* left = parseTerm();
        while (true) {
            skipWhitespace();
            if (pos < input.size() && input[pos] == '+') { pos++; left = new Add(left, parseTerm()); } 
            else if (pos < input.size() && input[pos] == '-') { pos++; left = new Subtract(left, parseTerm()); } 
            else break;
        }
        return left;
    }

    Expression* parse(const std::string& str) { input = str; pos = 0; return parseExpr(); }
};

int main() {
    SetConsoleOutputCP(CP_UTF8);
    Parser parser;
    std::string equation;

    std::cout << "=====================================================\n";
    std::cout << "           Symbolic Differentiation Engine           \n";
    std::cout << "Support: + - * / ^, sqrt(), e, pi, log(), ln(), sin()\n";
    std::cout << "-----------------------------------------------------\n\n";

    while (true) {
        std::cout << "Enter f(x) = ";
        if (!std::getline(std::cin, equation)) break;
        if (equation == "exit" || equation == "quit") break;
        if (equation.empty()) continue;

        try {
            Expression* f = parser.parse(equation);
            Expression* df = f->diff();
            Expression* df_simp = df->simplify();
            
            std::cout << "  => f(x)  = "; f->print(); std::cout << "\n";
            std::cout << "  => f'(x) = "; df_simp->print(); std::cout << "\n";

            std::cout << "\nEvaluate at x? (Enter a number, or press Enter to skip): ";
            std::string val_str;
            std::getline(std::cin, val_str);

            if (!val_str.empty()) {
                double x_val = std::stod(val_str);
                std::map<std::string, double> env;
                env["x"] = x_val;
                
                std::cout << "  [Result] f(" << x_val << ") = " << f->evaluate(env) << "\n";
                std::cout << "  [Result] f'(" << x_val << ") = " << df_simp->evaluate(env) << "\n";
            }

            delete f; delete df; delete df_simp;
        } catch (const std::exception& e) {
            std::cout << "  [Error] " << e.what() << "\n";
        }
        std::cout << "-------------------------------------------------\n";
    }
    return 0;
}