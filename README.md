# 🗄️ Zadanie 10 – cvičenie 11 | Qt klient-server DB

**C++ · Qt 6 · TCP · MySQL · GitHub Codespaces**

> Klient zadáva iba **priezvisko**. Server ho uloží do MySQL a klient zobrazí tabuľku zoradenú vzostupne alebo zostupne.

```text
 ┌─────────────────┐      TCP / 12345      ┌─────────────────┐      SQL      ┌───────────┐
 │ Qt klient (GUI) │ ◄───────────────────► │ Server (konzola)│ ◄──────────► │   MySQL   │
 └─────────────────┘                       └─────────────────┘             └───────────┘
```

---

## 📁 Súbory

| Súbor | Na čo slúži |
| --- | --- |
| [`server/main.cpp`](server/main.cpp) | Konzolový server – prijíma požiadavky klienta, ukladá a číta priezviská z MySQL |
| [`client/main.cpp`](client/main.cpp) | Grafické okno Qt – zadanie priezviska, tlačidlá a tabuľka |
| [`server/CMakeLists.txt`](server/CMakeLists.txt) | Samostatný projekt servera |
| [`client/CMakeLists.txt`](client/CMakeLists.txt) | Samostatný projekt klienta |
| [`db_tab.sql`](db_tab.sql) | Vytvorenie databázy a jednostĺpcovej tabuľky |
| [`setup.sh`](setup.sh) | Príprava MySQL a kompilácia |
| [`.devcontainer/`](.devcontainer/) | Ubuntu, Qt a grafická plocha online |
| [`run.yml`](.github/workflows/run.yml) | Automatický test aplikácie na GitHube |

---

## 🚀 1. Spustenie online – GitHub Codespaces

1. V tomto repozitári otvor **Code → Codespaces → Create codespace on main**.
2. Počkaj na vytvorenie prostredia (prvýkrát to môže trvať niekoľko minút).
3. V termináli sa automaticky nainštaluje Qt a MySQL, vytvorí databáza a skompilujú oba programy. Ak treba dokončiť prípravu ručne, zadaj:

```bash
bash setup.sh
```

### Terminál 1 – server

```bash
./build/server/server
```

Server vypíše, že beží na porte 12345. Nechaj ho spustený.

### Terminál 2 – klient

V paneli Terminal klikni na **+** a do druhého terminálu zadaj:

```bash
./build/client/client
```

### 🖥️ Kde uvidíš grafické okno?

1. V dolnom paneli Codespaces otvor kartu **PORTS** (vedľa TERMINAL).
2. Pri porte **6080 – Qt grafická plocha (noVNC)** klikni na ikonu zemegule / **Open in Browser**.
3. V otvorenej karte klikni na **Connect**. Ak si vypýta heslo, zadaj `vscode`.
4. Zobrazí sa vzdialená pracovná plocha s oknom Qt klienta.

> [!IMPORTANT]
> Port 6080 ponechaj v režime **Private**. Porty MySQL a servera netreba sprístupňovať na internet. Ubuntu ani Qt nemusíš inštalovať do svojho počítača.

Ak port 6080 nevidíš, v karte PORTS zvoľ **Forward a Port** a zadaj `6080`. Ak sa grafická plocha nepripojí, skontroluj, že Codespace bol vytvorený s konfiguráciou z tohto repozitára.

### 🛠️ Ak port 6080 zobrazuje bielu obrazovku

Otvor **nový terminál** v Codespaces a spusti:

```bash
git pull
bash grafika.sh
```

Skript pripraví samostatnú grafickú plochu, spustí server (ak ešte nebeží) aj Qt klienta. Po hlásení **Qt okno a noVNC su pripravene** klikni na vypísaný odkaz v termináli. Ak sa neotvorí, v karte **PORTS** pridaj port **6081** pomocou **Forward a Port**, ponechaj ho súkromný a otvor v prehliadači. Za jeho adresu doplň `/vnc.html?autoconnect=1&resize=scale`. Heslo je `vscode`.

Použi samostatnú kartu prehliadača, nie vstavaný Simple Browser. Terminál nechaj spustený, kým pracuješ s aplikáciou. Ctrl+C ukončí iba túto grafickú reláciu.

## 🖱️ 2. Používanie klienta

| Prvok | Funkcia |
| --- | --- |
| **Zadaj priezvisko** | Napíš napr. Novak |
| **Pridať** | Odošle priezvisko serveru a uloží ho do MySQL |
| **Vzostupne (A-Z)** | Zobrazí uložené priezviská podľa abecedy |
| **Zostupne (Z-A)** | Zobrazí ich v opačnom poradí |

Napríklad vlož postupne Zeman, Novak a Adam.

| Vzostupne | Zostupne |
| --- | --- |
| Adam | Zeman |
| Novak | Novak |
| Zeman | Adam |

Klient môžeš zatvoriť a znovu otvoriť; údaje v databáze sa nevymažú. Ďalšia kompilácia je potrebná iba po zmene kódu. Server ukončíš pomocou **Ctrl+C** v prvom termináli.

---

## 🔐 3. MySQL databáza

| Údaj | Hodnota |
| --- | --- |
| Server | `127.0.0.1` |
| Používateľ | `student` |
| Heslo | `SkolskyTest_11!` |
| Databáza | `cvicenie11` |
| Tabuľka | `Osoby` |

Tabuľka má presne **jeden stĺpec** – `priezvisko`. Nemá ID, meno ani vek.

```sql
CREATE TABLE IF NOT EXISTS Osoby (
    priezvisko VARCHAR(100) NOT NULL
);
```

Prístup do databázy z bežného terminálu:

```bash
mysql -h 127.0.0.1 -u student -p cvicenie11
```

Po zadaní školského hesla za `mysql>` môžeš použiť:

```sql
SHOW TABLES;
DESCRIBE Osoby;
SELECT * FROM Osoby ORDER BY priezvisko ASC;
SELECT * FROM Osoby ORDER BY priezvisko DESC;
EXIT;
```

> [!NOTE]
> Prihlasovacie údaje slúžia výhradne na lokálny školský projekt. Priezviská sa ukladajú do databázy, nie iba do tabuľky GUI.

---

## 🧠 4. Ako funguje program

1. Qt klient sa pripojí k serveru cez TCP na localhost (127.0.0.1), port 12345.
2. Klient odošle požiadavku `PRIDAJ`, `ASC` alebo `DESC` vo formáte JSON.
3. Server vykoná SQL príkaz.
4. Server odošle výsledok klientovi.
5. Klient zobrazí prijaté priezviská v grafickej tabuľke.

Server používa `QCoreApplication`, `QTcpServer`, `QSqlDatabase` a `QSqlQuery`. Klient používa `QApplication`, `QTcpSocket`, `QLineEdit`, `QPushButton` a `QTableWidget`.

Zoraďovanie sa vykonáva priamo v MySQL cez `ORDER BY priezvisko ASC` alebo `DESC`. Priezvisko je vložené pomocou pripraveného SQL dotazu s parametrom.

## 🧪 5. Automatické spustenie cez GitHub Actions

1. Otvor **Actions → Qt klient-server - Zadanie 10**.
2. Vyber existujúci beh alebo **Run workflow**.
3. Otvor **spustenie → Test GUI, TCP and MySQL**.

Test spustí skutočnú MySQL databázu, Qt server a grafického Qt klienta v offscreen režime. Vloží tri testovacie priezviská, stlačí tlačidlá grafického rozhrania a skontroluje obe poradia. V časti **Artifacts → qt-klient** je snímka okna klienta po úspešnom teste.

GitHub Actions používa dočasnú databázu. Interaktívne zadávanie vlastných priezvisk je možné v Codespaces.

---

## 🔧 6. Kompilácia a Qt Creator

Ak zmeníš kód, stačí:

```bash
cmake -S server -B build/server
cmake --build build/server -j2
cmake -S client -B build/client
cmake --build build/client -j2
```

Ak vyučujúci vyžaduje otvorenie projektov priamo v Qt Creatore, inštaláciu vykonaj **v Codespaces**:

```bash
sudo apt install -y qtcreator
qtcreator
```

V grafickej ploche otvor oba projekty pomocou príslušných súborov `server/CMakeLists.txt` a `client/CMakeLists.txt`.

## 🛠️ 7. Časté problémy

- **Server nie je spusteny:** najprv spusti server v prvom termináli.
- **Chyba pripojenia do MySQL:** spusti `sudo service mysql start` alebo `bash setup.sh`.
- **CMake / Qt nebola nájdená:** spusti `bash setup.sh`.
- **Client sa nezobrazuje:** otvor port 6080 (noVNC), pripoj sa na grafickú plochu.
- Po zmene súborov na GitHube zadaj `git pull` a znovu ich skompiluj.

## 📦 8. Odovzdanie

Na GitHube klikni **Code → Download ZIP**. Hlavné riešenie je v priečinkoch `server`, `client` a v `db_tab.sql`. Projekt obsahuje aj prípravu online prostredia a tento návod.

---

*Samostatná implementácia finálnej modifikovanej verzie podľa zadania (iba priezvisko). Pôvodný archív qt-app2.zip nebol súčasťou podkladov.*
