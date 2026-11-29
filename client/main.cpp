#include <QApplication>
#include <QWidget>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QHeaderView>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTcpSocket>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>

QJsonObject posli(QString prikaz, QString priezvisko = "")
{
    QTcpSocket socket;
    socket.connectToHost("127.0.0.1", 12345);
    if (!socket.waitForConnected(3000))
        return {{"chyba", "Server nie je spusteny."}};

    QJsonObject sprava{{"prikaz", prikaz}, {"priezvisko", priezvisko}};
    socket.write(QJsonDocument(sprava).toJson(QJsonDocument::Compact) + "\n");
    while (!socket.canReadLine()) {
        if (!socket.waitForReadyRead(3000))
            return {{"chyba", "Server neodpoveda."}};
    }
    return QJsonDocument::fromJson(socket.readLine()).object();
}

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QWidget okno;
    okno.setWindowTitle("Zadanie 10 - Qt klient");
    okno.resize(520, 430);

    auto *layout = new QVBoxLayout(&okno);
    auto *nadpis = new QLabel("<h2>Zoznam priezvisk</h2>");
    auto *riadok = new QHBoxLayout;
    auto *vstup = new QLineEdit;
    vstup->setPlaceholderText("Zadaj priezvisko");
    vstup->setMaxLength(100);
    auto *pridaj = new QPushButton("Pridať");
    riadok->addWidget(vstup);
    riadok->addWidget(pridaj);

    auto *tlacidla = new QHBoxLayout;
    auto *asc = new QPushButton("Vzostupne (A-Z)");
    auto *desc = new QPushButton("Zostupne (Z-A)");
    tlacidla->addWidget(asc);
    tlacidla->addWidget(desc);

    auto *tabulka = new QTableWidget(0, 1);
    tabulka->setHorizontalHeaderLabels({"Priezvisko"});
    tabulka->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    tabulka->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto *stav = new QLabel;
    layout->addWidget(nadpis);
    layout->addLayout(riadok);
    layout->addLayout(tlacidla);
    layout->addWidget(tabulka);
    layout->addWidget(stav);

    auto zobraz = [&](QString prikaz) {
        QJsonObject odpoved = posli(prikaz);
        if (!odpoved.contains("osoby")) {
            stav->setText(odpoved.value("chyba").toString("Neplatna odpoved."));
            return;
        }

        QJsonArray osoby = odpoved.value("osoby").toArray();
        tabulka->setRowCount(osoby.size());
        for (int i = 0; i < osoby.size(); i++)
            tabulka->setItem(i, 0, new QTableWidgetItem(osoby[i].toString()));

        stav->setText(QString("Počet záznamov: %1").arg(osoby.size()));
    };

    QObject::connect(pridaj, &QPushButton::clicked, [&]() {
        QJsonObject odpoved = posli("PRIDAJ", vstup->text());
        if (!odpoved.value("ok").toBool()) {
            stav->setText(odpoved.value("chyba").toString("Chyba ukladania."));
            return;
        }
        vstup->clear();
        zobraz("ASC");
    });

    QObject::connect(vstup, &QLineEdit::returnPressed, pridaj, &QPushButton::click);
    QObject::connect(asc, &QPushButton::clicked, [&]() { zobraz("ASC"); });
    QObject::connect(desc, &QPushButton::clicked, [&]() { zobraz("DESC"); });

    okno.show();
    zobraz("ASC");

    if (app.arguments().contains("--test")) {
        for (const QString &meno : {QString("Zeman"), QString("Novak"), QString("Adam")}) {
            vstup->setText(meno);
            pridaj->click();
        }
        asc->click();
        if (tabulka->rowCount() != 3 ||
            tabulka->item(0, 0)->text() != "Adam" ||
            tabulka->item(1, 0)->text() != "Novak" ||
            tabulka->item(2, 0)->text() != "Zeman")
            return 1;
        qInfo() << "ASC: Adam, Novak, Zeman";

        desc->click();
        if (tabulka->rowCount() != 3 ||
            tabulka->item(0, 0)->text() != "Zeman" ||
            tabulka->item(1, 0)->text() != "Novak" ||
            tabulka->item(2, 0)->text() != "Adam")
            return 1;
        qInfo() << "DESC: Zeman, Novak, Adam";

        asc->click();
        app.processEvents();
        if (!okno.grab().save("qt-klient.png"))
            return 1;
        return 0;
    }

    return app.exec();
}
