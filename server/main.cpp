#include <QCoreApplication>
#include <QTcpServer>
#include <QTcpSocket>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QVariant>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>

QJsonObject spracuj(const QJsonObject &sprava)
{
    QString prikaz = sprava.value("prikaz").toString();
    QSqlQuery query;

    if (prikaz == "PRIDAJ") {
        QString priezvisko = sprava.value("priezvisko").toString().trimmed();
        if (priezvisko.isEmpty() || priezvisko.size() > 100)
            return {{"chyba", "Zadaj priezvisko (1 az 100 znakov)."}};

        query.prepare("INSERT INTO Osoby (priezvisko) VALUES (?)");
        query.addBindValue(priezvisko);
        if (!query.exec())
            return {{"chyba", query.lastError().text()}};

        qInfo() << "Ulozene:" << priezvisko;
        return {{"ok", true}};
    }

    if (prikaz == "ASC" || prikaz == "DESC") {
        QString sql = "SELECT priezvisko FROM Osoby ORDER BY priezvisko " + prikaz;
        if (!query.exec(sql))
            return {{"chyba", query.lastError().text()}};

        QJsonArray osoby;
        while (query.next())
            osoby.append(query.value(0).toString());

        qInfo() << "Zoradenie:" << prikaz;
        return {{"osoby", osoby}};
    }

    return {{"chyba", "Neznamy prikaz."}};
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    QSqlDatabase db = QSqlDatabase::addDatabase("QMYSQL");
    db.setHostName("127.0.0.1");
    db.setDatabaseName("cvicenie11");
    db.setUserName("student");
    db.setPassword("SkolskyTest_11!");
    if (!db.open()) {
        qCritical() << db.lastError().text();
        return 1;
    }

    QTcpServer server;
    if (!server.listen(QHostAddress::LocalHost, 12345)) {
        qCritical() << server.errorString();
        return 1;
    }
    qInfo() << "Server bezi na porte" << server.serverPort();

    QObject::connect(&server, &QTcpServer::newConnection, [&]() {
        while (server.hasPendingConnections()) {
            QTcpSocket *socket = server.nextPendingConnection();
            QObject::connect(socket, &QTcpSocket::readyRead, socket, [socket]() {
                while (socket->canReadLine()) {
                    QJsonObject sprava = QJsonDocument::fromJson(socket->readLine()).object();
                    QJsonObject odpoved = spracuj(sprava);
                    socket->write(QJsonDocument(odpoved).toJson(QJsonDocument::Compact) + "\n");
                }
            });
            QObject::connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
        }
    });

    return app.exec();
}
