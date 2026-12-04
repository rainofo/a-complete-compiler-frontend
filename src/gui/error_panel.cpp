// error_panel.cpp - 输出/错误面板实现

#include "error_panel.h"
#include <QScrollBar>

ErrorPanel::ErrorPanel(QWidget* parent): QWidget(parent){
    QVBoxLayout* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);

    textBrowser = new QTextBrowser();
    textBrowser->setOpenLinks(false);   // 禁用外部链接，纯展示
    layout->addWidget(textBrowser);

    textBrowser->setStyleSheet(
        "QTextBrowser {"
        "  font-family: 'Consolas', 'Courier New', monospace;"
        "  font-size: 12px;"
        "  background-color: #ffffff; color: #333333;"
        "  border: none;"
        "  selection-background-color: #cce5ff;"
        "}"
    );
}

// 每条消息用 <span> + 行内样式控制颜色
void ErrorPanel::addMessage(const QString& message, bool isError, int lineNumber) {
    QString html;
    if (isError) {
        html = "<span style='color: #cc0000;'>";
        if (lineNumber > 0)
            html += QString("[line %1] ").arg(lineNumber);
        html += message + "</span>";
    } else {
        html = "<span style='color: #555555;'>" + message + "</span>"; // html结束标签
    }
    textBrowser->append(html);

    // 自动滚到底部
    QScrollBar* scrollBar = textBrowser->verticalScrollBar();
    if (scrollBar)
        scrollBar->setValue(scrollBar->maximum());
}

void ErrorPanel::clear() {
    textBrowser->clear();
}
