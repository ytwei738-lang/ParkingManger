#ifndef TCPSERVER_H
#define TCPSERVER_H

#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QDebug>

// TCP通知服务器：接收PHP发来的预约更新通知
// PHP预约成功后 → TCP → Qt立即更新饼图，无需轮询
class TcpNotifyServer : public QObject
{
    Q_OBJECT

public:
    explicit TcpNotifyServer(QObject *parent = nullptr);
    ~TcpNotifyServer();

    bool start(quint16 port = 9527);
    void stop();

signals:
    void reservationUpdated();   // 预约数据变更

private slots:
    void onNewConnection();
    void onReadyRead();

private:
    QTcpServer *m_server;
    QTcpSocket *m_clientSocket = nullptr;
};

#endif // TCPSERVER_H
