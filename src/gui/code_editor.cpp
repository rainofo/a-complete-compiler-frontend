// code_editor.cpp - 代码编辑器实现

#include "code_editor.h"
#include <QPainter>
#include <QTextBlock>

LineNumberArea::LineNumberArea(CodeEditor* editor): QWidget(editor), codeEditor(editor){
}   // 行号区在代码编辑区左侧

QSize LineNumberArea::sizeHint() const {
    return QSize(codeEditor->lineNumberAreaWidth(), 0); // 宽计算，高度跟随父组件
}

void LineNumberArea::paintEvent(QPaintEvent* event) {
    codeEditor->lineNumberAreaPaintEvent(event);
}

CodeEditor::CodeEditor(QWidget* parent): QPlainTextEdit(parent){
    lineNumberArea = new LineNumberArea(this);

    // 重新计算行号区域宽度
    connect(this, &QPlainTextEdit::blockCountChanged, this, &CodeEditor::updateLineNumberAreaWidth);
    // 高亮当前行
    connect(this, &QPlainTextEdit::cursorPositionChanged, this, &CodeEditor::highlightCurrentLine);
    // 编辑区滚动/重绘时同步更新行号区
    connect(this, &QPlainTextEdit::updateRequest, this, &CodeEditor::updateLineNumberArea);

    setStyleSheet(
        "QPlainTextEdit {"
        "  background-color: #ffffff; color: #222222;"
        "  selection-background-color: #cce5ff;"
        "  selection-color: #222222;"
        "  border: 1px solid #cccccc;"
        "}"
    );

    QFont font("Consolas", 12);
    font.setStyleHint(QFont::Monospace);    // 等宽字体
    setFont(font);
    setTabStopDistance(4 * QFontMetricsF(font).horizontalAdvance(' '));

    updateLineNumberAreaWidth(0);
    highlightCurrentLine();
}

// 行号宽度 = 边距 + 数字宽度 × 位数
int CodeEditor::lineNumberAreaWidth() const {
    int digits = 1;
    int mx = qMax(1, blockCount());
    while (mx >= 10) { mx /= 10; digits++; }
    // 取当前字符9的宽度为1个数位的宽度
    return 10 + QFontMetricsF(font()).horizontalAdvance('9') * digits;
}

// 行数变化时调整左侧边距，为行号区腾出空间
void CodeEditor::updateLineNumberAreaWidth(int /* newBlockCount */) {
    setViewportMargins(lineNumberAreaWidth(), 0, 0, 0);
}

// 滚动或编辑时同步更新行号区位置
void CodeEditor::updateLineNumberArea(const QRect& rect, int dy) {
    if (dy)
        lineNumberArea->scroll(0, dy);
    else
        lineNumberArea->update(0, rect.y(), lineNumberArea->width(), rect.height());
    if (rect.contains(viewport()->rect()))
        updateLineNumberAreaWidth(0);
}

void CodeEditor::resizeEvent(QResizeEvent* event) {
    QPlainTextEdit::resizeEvent(event);
    QRect cr = contentsRect();
    lineNumberArea->setGeometry(
        QRect(cr.left(), cr.top(), lineNumberAreaWidth(), cr.height()));
}

// 当前行淡蓝色背景
void CodeEditor::highlightCurrentLine() {
    QList<QTextEdit::ExtraSelection> extraSelections;   // 创建额外选区
    if (!isReadOnly()) {
        QTextEdit::ExtraSelection selection;
        selection.format.setBackground(QColor("#e8f0fe"));  // 浅蓝
        selection.format.setProperty(QTextFormat::FullWidthSelection, true);    // 全宽度
        selection.cursor = textCursor();    // 光标位置和选中状态
        selection.cursor.clearSelection();  // 清除文本选择
        extraSelections.append(selection);
    }
    setExtraSelections(extraSelections);    // 应用
}

// 绘制可见区域的行号
void CodeEditor::lineNumberAreaPaintEvent(QPaintEvent* event) {
    QPainter painter(lineNumberArea);
    painter.fillRect(event->rect(), QColor("#f0f0f0")); // 填充浅灰色

    QTextBlock block = firstVisibleBlock(); // 第一个可见块
    int blockNumber = block.blockNumber();  // 编号
    int top = qRound(blockBoundingGeometry(block).translated(contentOffset()).top());   // 顶部y值
    int bottom = top + qRound(blockBoundingRect(block).height()); // 加上高度得到底部y值

    while (block.isValid() && top <= event->rect().bottom()) {
        if (block.isVisible() && bottom >= event->rect().top()) {
            QString number = QString::number(blockNumber + 1);
            painter.setPen(QColor("#999999"));
            painter.drawText(0, top, lineNumberArea->width() - 4,   // 宽留4px边距
                             QFontMetricsF(font()).height(),
                             Qt::AlignRight, number);   // 右对齐
        }
        block = block.next();
        top = bottom;
        bottom = top + qRound(blockBoundingRect(block).height());
        blockNumber++;
    }
}
