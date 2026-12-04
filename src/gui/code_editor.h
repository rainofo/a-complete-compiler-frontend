// code_editor.h - 带行号显示的代码编辑器

#ifndef CODE_EDITOR_H
#define CODE_EDITOR_H

#include <QPlainTextEdit>   // QT文本编辑器
#include <QWidget>          // QT窗口

class CodeEditor;

// 左侧行号区
class LineNumberArea : public QWidget {
public:
    explicit LineNumberArea(CodeEditor* editor);    // 只能显示调用
    QSize sizeHint() const override;    // 获取尺寸

protected:
    void paintEvent(QPaintEvent* event) override;   // 绘制事件

private:
    CodeEditor* codeEditor; // 指向编辑器的指针
};

class CodeEditor : public QPlainTextEdit {
    Q_OBJECT    // Qt 元对象宏，支持信号槽
public:
    explicit CodeEditor(QWidget* parent = nullptr);

    void lineNumberAreaPaintEvent(QPaintEvent* event);  // 绘制行号
    int lineNumberAreaWidth() const;                    // 计算行号区域宽度

protected:
    void resizeEvent(QResizeEvent* event) override;

private slots:
    void updateLineNumberAreaWidth(int newBlockCount);   // 行数变化时调整边距
    void highlightCurrentLine();                         // 光标所在行淡蓝背景
    void updateLineNumberArea(const QRect& rect, int dy); // 滚动时同步重绘

private:
    QWidget* lineNumberArea;
};

#endif // CODE_EDITOR_H
