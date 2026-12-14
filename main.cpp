// Qabulxona (poliklinika) navbati simulyatori.
// 1-rejim: topshiriq (aniq ma'lumot). 2-rejim: tasodifiy bemorlar, oynachalar, imtiyozli navbat.
// Simulator - faqat hisob-kitob; qolgan funksiyalar - kiritish va chiqarish.
#include <iostream>
#include <iomanip>
#include <fstream>
#include <queue>
#include <vector>
#include <string>
#include <sstream>
#include <random>
#include <algorithm>
#include <stdexcept>
using namespace std;

struct Config {
    int workMinutes   = 480;   // ish kuni: 8 soat
    int startHour     = 9;     // 09:00
    int numWindows    = 2;
    int minService    = 2;
    int maxService    = 8;
    int arrivalChance = 30;    // har daqiqada bemor kelish ehtimoli (%)
    int rushChance    = 60;    // gavjum vaqtda (%)
    int rushStart     = 240;   // 13:00
    int rushEnd       = 300;   // 14:00
    int vipChance     = 15;    // imtiyozli bemor (%)
    unsigned seed     = 42;
    bool verbose      = true;
    bool taskStyle    = false; // true: topshiriq namunasidagi qatorlar
};

struct Bemor {
    string ism;                 // bo'sh bo'lsa "#id"
    int    keldi       = 0;     // kelgan daqiqa
    int    id          = 0;
    int    serviceTime = 0;
    bool   vip         = false;

    string label() const { return ism.empty() ? "#" + to_string(id) : ism; }
};

struct Window {                 // oynacha (shifokor)
    bool  busy        = false;
    Bemor current;
    int   remaining   = 0;
    int   served      = 0;
    int   busyMinutes = 0;
};

struct Stats {
    int    arrived = 0, served = 0;
    int    vipServed = 0, normalServed = 0;
    long   totalWait = 0, vipWait = 0, normalWait = 0;
    int    maxWait = 0;
    string maxWaitName;
    int    maxQueue = 0, maxQueueTime = 0;
};

class Simulator {
    Config cfg;
    mt19937 rng;
    queue<Bemor> vipQ, normalQ;   // FIFO navbatlar
    vector<Window> windows;
    Stats st;
    int nextId = 1;
    bool scripted = false;
    vector<Bemor> script;
    size_t nextScript = 0;

    int randomInt(int a, int b) {
        uniform_int_distribution<int> d(a, b);
        return d(rng);
    }
    bool chance(int percent) { return randomInt(1, 100) <= percent; }

    void arrive(const Bemor& p, int t, vector<string>& ev) {
        (p.vip ? vipQ : normalQ).push(p);
        st.arrived++;
        if (!cfg.taskStyle)
            ev.push_back(timeText(t) + "  Keldi: " + p.label() + (p.vip ? " (imtiyozli)" : "") +
                         ", xizmat " + to_string(p.serviceTime) + " daq");
    }

public:
    explicit Simulator(const Config& c) : cfg(c), rng(c.seed), windows(c.numWindows) {}

    // Ro'yxat kelish vaqti bo'yicha tartiblangan bo'lishi kerak
    void setScript(vector<Bemor> list, int service) {
        scripted = true;
        for (size_t i = 0; i < list.size(); i++) {
            list[i].id = (int)i + 1;
            list[i].serviceTime = service;
        }
        script = list;
    }

    string timeText(int t) const {
        int m = cfg.startHour * 60 + t;
        ostringstream o;
        o << setfill('0') << setw(2) << (m / 60) % 24 << ":" << setw(2) << m % 60;
        return o.str();
    }

    bool arrivalsOpen(int t) const {
        return scripted ? nextScript < script.size() : t < cfg.workMinutes;
    }

    // Bitta daqiqa
    vector<string> step(int t) {
        vector<string> ev;

        // (1) tugaganlar bo'shaydi
        for (size_t i = 0; i < windows.size(); i++) {
            Window& w = windows[i];
            if (w.busy && --w.remaining == 0) {
                w.busy = false;
                if (!cfg.taskStyle)
                    ev.push_back(timeText(t) + "  Oynacha " + to_string(i + 1) + ": " +
                                 w.current.label() + " xizmatni tugatdi");
            }
        }

        // (2) yangi kelganlar
        if (scripted) {
            while (nextScript < script.size() && script[nextScript].keldi <= t)
                arrive(script[nextScript++], t, ev);
        } else if (t < cfg.workMinutes) {
            bool rush = t >= cfg.rushStart && t < cfg.rushEnd;
            if (chance(rush ? cfg.rushChance : cfg.arrivalChance)) {
                Bemor p;
                p.id = nextId++;
                p.keldi = t;
                p.serviceTime = randomInt(cfg.minService, cfg.maxService);
                p.vip = chance(cfg.vipChance);
                arrive(p, t, ev);
            }
        }

        // (3) bo'sh oynachaga chaqirish (avval imtiyozlilar)
        for (size_t i = 0; i < windows.size(); i++) {
            Window& w = windows[i];
            if (w.busy) continue;
            queue<Bemor>* q = !vipQ.empty() ? &vipQ : !normalQ.empty() ? &normalQ : nullptr;
            if (!q) break;                       // navbat bo'sh

            Bemor p = q->front();
            q->pop();
            int wait = t - p.keldi;

            w.busy = true;
            w.current = p;
            w.remaining = p.serviceTime;
            w.served++;

            st.served++;
            st.totalWait += wait;
            if (p.vip) { st.vipServed++;    st.vipWait += wait; }
            else       { st.normalServed++; st.normalWait += wait; }
            if (st.maxWaitName.empty() || wait > st.maxWait) {
                st.maxWait = wait;
                st.maxWaitName = p.label();
            }

            if (cfg.taskStyle)
                ev.push_back("t=" + to_string(t) + ": " + p.label() +
                             " qabulga kirdi, kutdi: " + to_string(wait));
            else
                ev.push_back(timeText(t) + "  Oynacha " + to_string(i + 1) + ": " + p.label() +
                             " chaqirildi (kutdi " + to_string(wait) + " daq)");
        }

        // (4) statistika
        if (inQueue() > st.maxQueue) { st.maxQueue = inQueue(); st.maxQueueTime = t; }
        for (size_t i = 0; i < windows.size(); i++)
            if (windows[i].busy) windows[i].busyMinutes++;

        return ev;
    }

    int inQueue() const { return (int)(vipQ.size() + normalQ.size()); }
    int inService() const {
        int c = 0;
        for (size_t i = 0; i < windows.size(); i++) if (windows[i].busy) c++;
        return c;
    }
    bool isIdle() const { return inQueue() == 0 && inService() == 0; }
    const Stats& stats() const { return st; }
    const vector<Window>& getWindows() const { return windows; }
};

// Bo'sh Enter = standart qiymat, xato kiritilsa qayta so'raydi
int readInt(const string& prompt, int def, int lo, int hi) {
    while (true) {
        cout << prompt << " [" << def << ", " << lo << ".." << hi << "]: ";
        string line;
        if (!getline(cin, line)) return def;
        if (line.empty()) return def;
        try {
            size_t used = 0;
            int v = stoi(line, &used);
            if (used != line.size()) throw invalid_argument("x");
            if (v < lo || v > hi) { cout << "  Chegaradan tashqari, qayta kiriting.\n"; continue; }
            return v;
        } catch (const exception&) {
            cout << "  Bu son emas, qayta kiriting.\n";
        }
    }
}

double safeDiv(double a, double b) { return b == 0 ? 0.0 : a / b; }

vector<Bemor> readPatients() {
    vector<Bemor> list;
    if (readInt("Namuna (Ali 0, Vali 1, Sobir 2)? 1=ha, 0=o'zim kiritaman", 1, 0, 1) == 1) {
        const char* names[] = {"Ali", "Vali", "Sobir"};
        for (int i = 0; i < 3; i++) { Bemor p; p.ism = names[i]; p.keldi = i; list.push_back(p); }
        return list;
    }
    int n = readInt("Bemorlar soni", 5, 1, 1000);
    for (int i = 1; i <= n; i++) {
        while (true) {
            cout << "Bemor " << i << " - ism va kelish daqiqasi (masalan: Ali 0): ";
            string line, extra;
            if (!getline(cin, line)) { i = n; break; }
            istringstream in(line);
            Bemor p;
            if (in >> p.ism >> p.keldi && !(in >> extra) && p.keldi >= 0 && p.keldi <= 100000) {
                list.push_back(p);
                break;
            }
            cout << "  Noto'g'ri format. Ism, bo'sh joy, 0..100000 oralig'ida son yozing.\n";
        }
    }
    stable_sort(list.begin(), list.end(),
                [](const Bemor& a, const Bemor& b) { return a.keldi < b.keldi; });
    return list;
}

Stats runTask(const vector<Bemor>& list, int service, int doctors, bool print) {
    Config c;
    c.numWindows = doctors;
    c.taskStyle = true;
    Simulator sim(c);
    sim.setScript(list, service);
    for (int t = 0; sim.arrivalsOpen(t) || !sim.isIdle(); t++) {
        vector<string> ev = sim.step(t);
        if (print)
            for (size_t i = 0; i < ev.size(); i++) cout << ev[i] << "\n";
    }
    return sim.stats();
}

// Tajriba: 1 va 2 shifokor, xizmat 2, 3, 5 daqiqa. Jadval + CSV fayl
void experiment(const vector<Bemor>& list) {
    ofstream csv("natijalar.csv");
    csv << "shifokorlar,xizmat_daqiqa,ortacha_kutish,eng_uzoq_kutish,xizmat_olganlar\n";
    cout << "\nShifokor | Xizmat (daq) | O'rtacha kutish | Eng uzoq kutish | Xizmat olganlar\n";
    cout << "---------+--------------+-----------------+-----------------+----------------\n";
    int options[] = {2, 3, 5};
    for (int d = 1; d <= 2; d++) {
        for (int i = 0; i < 3; i++) {
            Stats r = runTask(list, options[i], d, false);
            double avg = safeDiv(r.totalWait, r.served);
            cout << setw(8) << d << " | " << setw(12) << options[i] << " | "
                 << setw(15) << fixed << setprecision(2) << avg << " | "
                 << setw(15) << r.maxWait << " | " << setw(15) << r.served << "\n";
            csv << d << "," << options[i] << "," << avg << "," << r.maxWait << "," << r.served << "\n";
        }
    }
    cout.unsetf(ios::floatfield);
    if (csv) cout << "Jadval natijalar.csv fayliga yozildi.\n";
    else     cout << "natijalar.csv faylini yozib bo'lmadi.\n";
}

void taskMode() {
    cout << "\n--- Topshiriq rejimi ---\n";
    vector<Bemor> list = readPatients();
    if (list.empty()) { cout << "Bemorlar yo'q.\n"; return; }
    int service = readInt("Shifokor bitta bemorga necha daqiqa sarflaydi", 3, 1, 120);
    int doctors = readInt("Shifokorlar soni (topshiriqda 1)", 1, 1, 10);

    cout << "\n";
    Stats s = runTask(list, service, doctors, true);
    cout << setprecision(4);
    cout << "O'rtacha kutish: " << safeDiv(s.totalWait, s.served) << " daqiqa\n";
    cout << "Eng uzoq kutish: " << s.maxWait << " daqiqa (" << s.maxWaitName << ")\n";
    cout << "Jami xizmat ko'rsatilgan bemorlar: " << s.served << "\n";

    if (readInt("\nTajriba jadvalini ko'rasizmi? 1=ha, 0=yo'q", 1, 0, 1) == 1)
        experiment(list);
}

Config askConfig() {
    Config c;
    cout << "\n--- Kengaytirilgan rejim ---\nStandart qiymat uchun Enter bosing.\n\n";
    c.numWindows    = readInt("Oynachalar soni", c.numWindows, 1, 10);
    c.arrivalChance = readInt("Oddiy vaqtda bemor kelish ehtimoli (%)", c.arrivalChance, 0, 100);
    c.rushChance    = readInt("Gavjum vaqtda (13:00-14:00) ehtimol (%)", c.rushChance, 0, 100);
    c.vipChance     = readInt("Imtiyozli bemorlar ulushi (%)", c.vipChance, 0, 100);
    c.minService    = readInt("Eng qisqa xizmat (daq)", c.minService, 1, 60);
    // standart qiymat minService dan kichik bo'lib qolmasligi kerak
    c.maxService    = readInt("Eng uzun xizmat (daq)", max(c.maxService, c.minService), c.minService, 120);
    c.seed          = (unsigned)readInt("Seed", (int)c.seed, 0, 1000000);
    c.verbose       = readInt("Har voqeani ko'rsatamizmi? 1=ha, 0=yo'q", 1, 0, 1) == 1;
    cout << "\n";
    return c;
}

void printReport(const Simulator& sim, const Config& cfg, int finish) {
    const Stats& s = sim.stats();
    int total = max(finish, cfg.workMinutes);
    cout << fixed << setprecision(1);
    cout << "\n=========== NATIJALAR ===========\n";
    cout << "Jami kelganlar:      " << s.arrived << "\n";
    cout << "Xizmat olganlar:     " << s.served << "\n";
    cout << "O'rtacha kutish:     " << safeDiv(s.totalWait, s.served) << " daq\n";
    cout << "  - imtiyozlilar:    " << safeDiv(s.vipWait, s.vipServed) << " daq (" << s.vipServed << " kishi)\n";
    cout << "  - oddiylar:        " << safeDiv(s.normalWait, s.normalServed) << " daq (" << s.normalServed << " kishi)\n";
    if (s.served > 0)
        cout << "Eng uzoq kutgan:     " << s.maxWaitName << " (" << s.maxWait << " daq)\n";
    cout << "Eng uzun navbat:     " << s.maxQueue << " kishi (soat " << sim.timeText(s.maxQueueTime) << ")\n";
    cout << "Ish kunidan keyin:   " << total - cfg.workMinutes << " daq\n";

    cout << "\nOynachalar:\n";
    const vector<Window>& ws = sim.getWindows();
    for (size_t i = 0; i < ws.size(); i++)
        cout << "  Oynacha " << i + 1 << ": " << ws[i].served << " bemor, bandlik "
             << safeDiv(ws[i].busyMinutes * 100.0, total) << "%\n";

    bool ok = s.arrived == s.served + sim.inQueue();
    cout << "\nTekshiruv (kelganlar = xizmatga kirganlar + navbatdagilar): " << (ok ? "OK" : "XATO!") << "\n";
}

void extendedMode() {
    Config cfg = askConfig();
    Simulator sim(cfg);
    int t = 0;
    for (; sim.arrivalsOpen(t) || !sim.isIdle(); t++) {
        vector<string> events = sim.step(t);
        if (!cfg.verbose) continue;
        if (t == cfg.workMinutes)
            cout << sim.timeText(t) << "  --- Eshik yopildi, navbatdagilar xizmat oladi ---\n";
        for (size_t i = 0; i < events.size(); i++) cout << events[i] << "\n";
    }
    printReport(sim, cfg, t - 1);   // oxirgi bajarilgan daqiqa
}

int main() {
    cout << "=== Qabulxona navbati simulyatori ===\n1 = Topshiriq rejimi\n2 = Kengaytirilgan rejim\n";
    if (readInt("Rejimni tanlang", 1, 1, 2) == 1) taskMode();
    else extendedMode();
    return 0;
}
