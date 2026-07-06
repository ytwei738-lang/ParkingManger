#include "tcpserver.h"

TcpNotifyServer::TcpNotifyServer(QObject *parent)
    : QObject(parent), m_server(new QTcpServer(this))
{
}

TcpNotifyServer::~TcpNotifyServer()
{
    stop();
}

bool TcpNotifyServer::start(quint16 port)
{
    if(!m_server->listen(QHostAddress::Any, port)) {
        qDebug() << "❌ TCP服务器启动失败:" << m_server->errorString();
        return false;
    }
    connect(m_server, &QTcpServer::newConnection, this, &TcpNotifyServer::onNewConnection);
    qDebug() << "🔌 TCP通知服务器已启动，端口:" << port;
    return true;
}

void TcpNotifyServer::stop()
{
    if(m_clientSocket) {
        m_clientSocket->close();
        m_clientSocket = nullptr;
    }
    m_server->close();
    qDebug() << "🔌 TCP通知服务器已停止";
}

void TcpNotifyServer::onNewConnection()
{
    // 只接受一个连接（PHP短连接，用完即断）
    if(m_clientSocket) {
        // 断开旧连接
        m_clientSocket->deleteLater();
    }
    m_clientSocket = m_server->nextPendingConnection();
    connect(m_clientSocket, &QTcpSocket::readyRead, this, &TcpNotifyServer::onReadyRead);
    qDebug() << "📡 PHP已连接";
}

void TcpNotifyServer::onReadyRead()
{
    QByteArray data = m_clientSocket->readAll();
    QString msg = QString::fromUtf8(data).trimmed();
    qDebug() << "📩 收到TCP通知:" << msg;

    if(msg == "reservation_updated") {
        emit reservationUpdated();
    }
    m_clientSocket->close();
    m_clientSocket = nullptr;
}
