// error_panel.h - 输出/错误信息面板
//   用 QTextBrowser + HTML 样式显示编译消息，错误红、信息灰

#ifndef ERROR_PANEL_H
#define ERROR_PANEL_H

#include <QWidget>
#include <QTextBrowser>
#include <QVBoxLayout>

class ErrorPanel : public QWidget {
    Q_OBJECT
public:
    explicit ErrorPanel(QWidget* parent = nullptr);

    // isError: true=红色, false=灰色;  lineNumber: -1 表示不显示行号
    void addMessage(const QString& message, bool isError = false, int lineNumber = -1);
    void clear();

private:
    QTextBrowser* textBrowser;
};

#endif // ERROR_PANEL_H
