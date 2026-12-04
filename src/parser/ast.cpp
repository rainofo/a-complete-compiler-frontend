// ast.cpp - AST 节点实现
// 该文件实现了抽象语法树(AST)节点的所有方法，包括构造函数、子节点管理、
// 树状结构打印以及节点类型到字符串的转换功能。

#include "ast.h"
#include <sstream>

// ASTNode 实现
// ASTNode 是抽象语法树的核心类，每个节点代表源代码中的一个语法结构。
// 节点通过 shared_ptr 管理子节点，形成一棵多叉树。

// 默认构造函数：创建一个程序根节点，所有成员初始化为默认值
ASTNode::ASTNode(): nodeType(ASTNodeType::PROGRAM), 
    value(""), dataType(TokenType::TOKEN_UNKNOWN), line(0), column(0){
}

// 带参数的构造函数：根据指定的节点类型、值和源码位置创建节点
ASTNode::ASTNode(ASTNodeType type, const std::string& val, int ln, int col)
    : nodeType(type), value(val), dataType(TokenType::TOKEN_UNKNOWN), line(ln), column(col){
}

void ASTNode::addChild(std::shared_ptr<ASTNode> child) {
    if (child) {
        children.push_back(child);
    }
}

// 获取子节点数量
int ASTNode::childCount() const {
    return static_cast<int>(children.size());
}

// 获取指定索引的子节点
std::shared_ptr<ASTNode> ASTNode::getChild(int index) const {
    if (index >= 0 && index < static_cast<int>(children.size())) {
        return children[index];
    }
    return nullptr;
}

// 递归打印 AST 为树状字符串
std::string ASTNode::toString(int depth) const {
    std::ostringstream oss;  // 使用字符串流构建输出

    // 缩进（每层4个空格）
    for (int i = 0; i < depth; i++) {
        oss << "    ";
    }

    // 节点信息：类型名 + 可选的值和行号
    oss << nodeTypeToString(nodeType);
    if (!value.empty()) {
        oss << " [" << value << "]";     // 如果节点有值则附加显示
    }
    if (line > 0) {
        oss << " (line " << line << ")"; // 附加上下文行号用于调试定位
    }
    oss << "\n";  // 每个节点占一行

    // 递归打印子节点
    for (const auto& child : children) {
        oss << child->toString(depth + 1);  // 子节点缩进增加一层
    }

    return oss.str();  // 返回拼接完成的字符串
}

// 将节点类型转为可读字符串
std::string ASTNode::nodeTypeToString(ASTNodeType type) {
    switch (type) {
        case ASTNodeType::PROGRAM:         return "Program";         
        case ASTNodeType::VAR_DECL:        return "VarDecl";         
        case ASTNodeType::FUNC_DECL:       return "FuncDecl";        
        case ASTNodeType::PARAM_DECL:      return "ParamDecl";       
        case ASTNodeType::TYPE_SPEC:       return "TypeSpec";        
        case ASTNodeType::COMPOUND_STMT:   return "CompoundStmt";    
        case ASTNodeType::EXPR_STMT:       return "ExprStmt";        
        case ASTNodeType::IF_STMT:         return "IfStmt";          
        case ASTNodeType::WHILE_STMT:      return "WhileStmt";       
        case ASTNodeType::FOR_STMT:        return "ForStmt";         
        case ASTNodeType::RETURN_STMT:     return "ReturnStmt";      
        case ASTNodeType::BREAK_STMT:      return "BreakStmt";
        case ASTNodeType::ASSIGN_EXPR:     return "AssignExpr";      
        case ASTNodeType::BINARY_EXPR:     return "BinaryExpr";      
        case ASTNodeType::UNARY_EXPR:      return "UnaryExpr";       
        case ASTNodeType::FUNC_CALL:       return "FuncCall";        
        case ASTNodeType::ID_EXPR:         return "IdExpr";          
        case ASTNodeType::INT_LITERAL:     return "IntLiteral";      
        case ASTNodeType::FLOAT_LITERAL:   return "FloatLiteral";    
        case ASTNodeType::CHAR_LITERAL:    return "CharLiteral";
        default:                           return "Unknown";         
    }
}
