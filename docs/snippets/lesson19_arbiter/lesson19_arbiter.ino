// Lesson 19: arbiter (teacher's board). Collects warriors by radio, runs the battle
// and shows the core in the browser: Wi-Fi "CoreWar", address 192.168.4.1
#include <WiFi.h>
#include <WebServer.h>
#include <esp_now.h>

#define AP_NAME "CoreWar"
#define AP_PASS "12345678"
#define RGB_PIN 48

#define CORE_SIZE 800  // 40 x 20 squares on the page
#define MAX_LEN 20
#define MIN_DIST 100
#define MAX_PROC 64
#define MAX_CYCLES 8000
#define PLAYERS 4

#define KIND_WARRIOR 1
#define KIND_ACK 2
#define KIND_RESULT 3

enum Opcode { DAT, MOV, ADD, SUB, JMP, JMZ, JMN, DJN, CMP, SPL };
enum Mode { IMM, DIR, IND };  // #  $  @
const char* OP_NAMES[] = {"DAT", "MOV", "ADD", "SUB", "JMP", "JMZ", "JMN", "DJN", "CMP", "SPL"};
const char MODE_CHARS[] = "#$@";

struct Cell {
  uint8_t op, ma, mb;
  int16_t a, b;
};

struct WarriorMsg {
  uint8_t kind;
  uint8_t from;
  uint8_t len;
  char name[13];
  Cell code[MAX_LEN];
};

struct ArbiterMsg {
  uint8_t kind;
  uint8_t player;  // ACK: whose warrior was accepted. RESULT: the winner, 0 = draw
  uint8_t battle;
};

// A warrior that takes part in the battle: player number and its process queue
struct Warrior {
  uint8_t id;
  uint16_t queue[MAX_PROC];
  uint8_t head;
  uint8_t count;
};

const Cell EMPTY = {DAT, DIR, DIR, 0, 0};
uint8_t broadcastAddr[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
int colors[PLAYERS + 1][3] = {{0, 0, 0}, {30, 0, 0}, {0, 30, 0}, {0, 0, 30}, {30, 20, 0}};

WebServer server(80);

// One mailbox per player: messages from different boards do not overwrite each other
WarriorMsg box[PLAYERS + 1];
volatile bool gotFrom[PLAYERS + 1];

WarriorMsg entries[PLAYERS + 1];  // accepted warriors, entries[id]
bool hasEntry[PLAYERS + 1];

Cell core[CORE_SIZE];
uint8_t owner[CORE_SIZE];  // player number who wrote the cell last, 0 nobody
Warrior warriors[PLAYERS];
int fighters = 0;
int cycle = 0;
int winner = -1;  // -1 no result yet, 0 draw, 1..4 player
int battleNo = 0;
bool running = false;
int speed = 20;  // cycles per second
unsigned long lastTick = 0;
unsigned long budget = 0;

// Declared up front only as a list of the page handlers: the IDE would add them itself
void handleRoot();
void handleState();
void handleCmd();

const char PAGE[] = R"rawliteral(
<!DOCTYPE html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width">
<title>Бой в памяти</title>
<style>body{font-family:sans-serif;margin:12px;background:#111;color:#eee}
canvas{width:100%;max-width:800px;image-rendering:pixelated;border:1px solid #555}
button{font-size:18px;margin:4px;padding:6px 14px}
td{padding:2px 10px}.sw{display:inline-block;width:14px;height:14px}</style></head><body>
<h2>Бой в памяти</h2>
<canvas id="c" width="800" height="400"></canvas>
<p id="st"></p>
<button onclick="cmd('new')">Новый бой</button>
<button onclick="cmd('run')">Старт / пауза</button>
<button onclick="cmd('clear')">Забыть бойцов</button>
<p>Скорость: <input type="range" min="0" max="100" value="43" oninput="sp(this.value)"> <span id="sv">20</span> циклов/с</p>
<table id="t"></table>
<script>
const COL = ['#222', '#e33', '#3c3', '#38f', '#ec3'];
const W = 40, S = 20;
const g = document.getElementById('c').getContext('2d');
function cmd(c, v) { fetch('/cmd?c=' + c + (v === undefined ? '' : '&v=' + v)); }
function sp(x) {
  const v = Math.round(Math.pow(10, x / 33.3));
  document.getElementById('sv').textContent = v;
  cmd('speed', v);
}
async function tick() {
  try {
    const d = await (await fetch('/state')).json();
    for (let i = 0; i < d.core.length; i++) {
      g.fillStyle = COL[d.core.charCodeAt(i) - 48];
      g.fillRect((i % W) * S, Math.floor(i / W) * S, S - 1, S - 1);
    }
    let rows = '';
    for (const w of d.w) {
      g.fillStyle = '#fff';
      for (const p of w.q) g.fillRect((p % W) * S + 6, Math.floor(p / W) * S + 6, S - 13, S - 13);
      rows += '<tr><td><span class="sw" style="background:' + COL[w.id] + '"></span> ' + w.id + '</td><td>' +
        w.name + '</td><td>' + 'команд: ' + w.len + '</td><td>' + (w.in ? 'процессов: ' + w.proc : 'ждёт боя') + '</td></tr>';
    }
    document.getElementById('t').innerHTML = rows;
    let s = 'Бой ' + d.battle + ', цикл ' + d.cycle + ' из ' + d.max + (d.run ? ' ▶' : ' ⏸');
    if (d.win == 0) s += ' — ничья';
    if (d.win > 0) s += ' — победил ' + d.win;
    document.getElementById('st').textContent = s;
  } catch (e) {}
  setTimeout(tick, 250);
}
tick();
</script></body></html>
)rawliteral";

void setup() {
  Serial.begin(115200);
  delay(1000);
  WiFi.mode(WIFI_AP_STA);  // access point for the browser and ESP-NOW at the same time
  WiFi.softAP(AP_NAME, AP_PASS, 1);
  if (esp_now_init() != ESP_OK) {
    Serial.println("Ошибка ESP-NOW");
  }
  esp_now_register_recv_cb(onReceive);
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, broadcastAddr, 6);
  peer.channel = 0;
  peer.encrypt = false;
  esp_now_add_peer(&peer);

  server.on("/", handleRoot);
  server.on("/state", handleState);
  server.on("/cmd", handleCmd);
  server.begin();
  clearCore();
  Serial.print("Сеть " AP_NAME ", адрес ");
  Serial.println(WiFi.softAPIP());
}

void loop() {
  server.handleClient();
  for (int id = 1; id <= PLAYERS; id++) {
    if (gotFrom[id]) {
      gotFrom[id] = false;
      acceptWarrior(id);
    }
  }
  runCycles();
}

// Speed is in cycles per second: the budget grows with time and every cycle spends 1000 of it
void runCycles() {
  unsigned long now = millis();
  budget = min(budget + (now - lastTick) * speed, 100000UL);
  lastTick = now;
  if (!running || winner >= 0) {
    budget = 0;
    return;
  }
  int done = 0;
  while (budget >= 1000 && winner < 0 && done < 500) {
    doCycle();
    budget -= 1000;
    done++;
  }
}

void acceptWarrior(int id) {
  WarriorMsg& m = box[id];
  if (m.from != id || m.len == 0 || m.len > MAX_LEN) {
    return;
  }
  m.name[12] = 0;
  for (int k = 0; m.name[k] != 0; k++) {
    if (!isalnum(m.name[k]) && m.name[k] != '-') {
      m.name[k] = '_';  // the name goes into JSON: no quotes or other surprises
    }
  }
  for (int k = 0; k < m.len; k++) {
    m.code[k].a = wrap(m.code[k].a);
    m.code[k].b = wrap(m.code[k].b);
    if (m.code[k].op > SPL || m.code[k].ma > IND || m.code[k].mb > IND) {
      Serial.printf("Боец от платы %d испорчен, не принят\n", id);
      return;
    }
  }
  entries[id] = m;
  hasEntry[id] = true;
  ArbiterMsg ack = {KIND_ACK, (uint8_t)id, (uint8_t)battleNo};
  esp_now_send(broadcastAddr, (uint8_t*)&ack, sizeof(ack));
  Serial.printf("Принят боец %s от платы %d:\n", m.name, id);
  for (int k = 0; k < m.len; k++) {
    Cell c = m.code[k];
    Serial.printf("%2d  %s %c%d, %c%d\n", k, OP_NAMES[c.op], MODE_CHARS[c.ma], signedValue(c.a), MODE_CHARS[c.mb],
                  signedValue(c.b));
  }
}

// Called automatically when a message arrives. Only copy it and set the flag!
void onReceive(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
  if (len != sizeof(WarriorMsg)) {
    return;
  }
  uint8_t from = data[1];
  if (from < 1 || from > PLAYERS) {
    return;
  }
  memcpy(&box[from], data, sizeof(WarriorMsg));
  gotFrom[from] = true;
}

void clearCore() {
  for (int i = 0; i < CORE_SIZE; i++) {
    core[i] = EMPTY;
    owner[i] = 0;
  }
}

void newBattle() {
  clearCore();
  fighters = 0;
  for (int id = 1; id <= PLAYERS; id++) {
    if (hasEntry[id]) {
      warriors[fighters].id = id;
      fighters++;
    }
  }
  int pos[PLAYERS];
  placeWarriors(pos);
  for (int i = 0; i < fighters; i++) {
    WarriorMsg& m = entries[warriors[i].id];
    for (int k = 0; k < m.len; k++) {
      core[wrap(pos[i] + k)] = m.code[k];
      owner[wrap(pos[i] + k)] = warriors[i].id;
    }
    warriors[i].head = 0;
    warriors[i].count = 0;
    pushProcess(i, pos[i]);
  }
  cycle = 0;
  winner = -1;
  running = false;
  battleNo++;
  rgbLedWrite(RGB_PIN, 0, 0, 0);
  Serial.printf("Бой %d: бойцов %d\n", battleNo, fighters);
}

// Random places, every two warriors at least MIN_DIST apart around the ring
void placeWarriors(int pos[]) {
  for (int tries = 0; tries < 1000; tries++) {
    bool ok = true;
    for (int i = 0; i < fighters && ok; i++) {
      pos[i] = random(CORE_SIZE);
      for (int j = 0; j < i; j++) {
        int d = abs(pos[i] - pos[j]);
        if (min(d, CORE_SIZE - d) < MIN_DIST) {
          ok = false;
        }
      }
    }
    if (ok) {
      return;
    }
  }
}

// Players move in turn, battle by battle the first one changes
void doCycle() {
  for (int k = 0; k < fighters; k++) {
    int i = (k + battleNo) % fighters;
    if (warriors[i].count > 0) {
      execute(i);
    }
  }
  cycle++;
  checkEnd();
}

void execute(int i) {
  int pc = popProcess(i);
  Cell ir = core[pc];
  int addrA = operandAddr(pc, ir.ma, ir.a);
  int addrB = operandAddr(pc, ir.mb, ir.b);
  // Both operands are read before anything is written
  Cell cellA = core[addrA];
  Cell cellB = core[addrB];
  int valueB = ir.mb == IMM ? ir.b : cellB.b;
  int next = wrap(pc + 1);

  switch (ir.op) {
    case DAT:
      return;  // the process dies: its address is not put back into the queue
    case MOV:
      if (ir.ma == IMM) {
        core[addrB].b = ir.a;
      } else {
        core[addrB] = cellA;
      }
      owner[addrB] = warriors[i].id;
      break;
    case ADD:
    case SUB:
      if (ir.ma == IMM) {
        core[addrB].b = wrap(ir.op == ADD ? cellB.b + ir.a : cellB.b - ir.a);
      } else {
        core[addrB].a = wrap(ir.op == ADD ? cellB.a + cellA.a : cellB.a - cellA.a);
        core[addrB].b = wrap(ir.op == ADD ? cellB.b + cellA.b : cellB.b - cellA.b);
      }
      owner[addrB] = warriors[i].id;
      break;
    case JMP:
      next = addrA;
      break;
    case JMZ:
      if (valueB == 0) {
        next = addrA;
      }
      break;
    case JMN:
      if (valueB != 0) {
        next = addrA;
      }
      break;
    case DJN:
      core[addrB].b = wrap(cellB.b - 1);
      owner[addrB] = warriors[i].id;
      if (core[addrB].b != 0) {
        next = addrA;
      }
      break;
    case CMP:
      if (ir.ma == IMM ? ir.a == cellB.b : sameCell(cellA, cellB)) {
        next = wrap(pc + 2);
      }
      break;
    case SPL:
      pushProcess(i, next);  // the old process goes on first, the new one after it
      next = addrA;
      break;
  }
  pushProcess(i, next);
}

// # - the number itself, $ - the cell at that distance, @ - take that cell's B field as one more distance
int operandAddr(int pc, int mode, int value) {
  if (mode == IMM) {
    return pc;
  }
  int p = wrap(pc + value);
  if (mode == DIR) {
    return p;
  }
  return wrap(p + core[p].b);
}

bool sameCell(Cell x, Cell y) {
  return x.op == y.op && x.ma == y.ma && x.mb == y.mb && x.a == y.a && x.b == y.b;
}

void pushProcess(int i, int pc) {
  Warrior& w = warriors[i];
  if (w.count < MAX_PROC) {
    w.queue[(w.head + w.count) % MAX_PROC] = pc;
    w.count++;
  }
}

int popProcess(int i) {
  Warrior& w = warriors[i];
  int pc = w.queue[w.head];
  w.head = (w.head + 1) % MAX_PROC;
  w.count--;
  return pc;
}

void checkEnd() {
  int alive = 0;
  int last = 0;
  for (int i = 0; i < fighters; i++) {
    if (warriors[i].count > 0) {
      alive++;
      last = warriors[i].id;
    }
  }
  bool over = fighters > 1 ? alive <= 1 : alive == 0;
  if (!over && cycle < MAX_CYCLES) {
    return;
  }
  winner = (alive == 1 && fighters > 1) ? last : 0;
  running = false;
  rgbLedWrite(RGB_PIN, colors[winner][0], colors[winner][1], colors[winner][2]);
  ArbiterMsg result = {KIND_RESULT, (uint8_t)winner, (uint8_t)battleNo};
  esp_now_send(broadcastAddr, (uint8_t*)&result, sizeof(result));
  if (winner == 0) {
    Serial.printf("Бой %d окончен на цикле %d: ничья\n", battleNo, cycle);
  } else {
    Serial.printf("Бой %d окончен на цикле %d: победил %s (плата %d)\n", battleNo, cycle, entries[winner].name, winner);
  }
}

void handleRoot() {
  server.send(200, "text/html", PAGE);
}

// The whole state as JSON: core is one digit per cell (who wrote it), q are process addresses
void handleState() {
  String s;
  s.reserve(CORE_SIZE + 1500);
  s = "{\"cycle\":" + String(cycle) + ",\"max\":" + String(MAX_CYCLES) + ",\"battle\":" + String(battleNo) +
      ",\"run\":" + String(running ? 1 : 0) + ",\"win\":" + String(winner) + ",\"core\":\"";
  for (int i = 0; i < CORE_SIZE; i++) {
    s += (char)('0' + owner[i]);
  }
  s += "\",\"w\":[";
  bool first = true;
  for (int id = 1; id <= PLAYERS; id++) {
    if (!hasEntry[id]) {
      continue;
    }
    int i = fighterIndex(id);
    s += first ? "{" : ",{";
    first = false;
    s += "\"id\":" + String(id) + ",\"name\":\"" + String(entries[id].name) + "\",\"len\":" + String(entries[id].len);
    s += ",\"in\":" + String(i >= 0 ? 1 : 0) + ",\"proc\":" + String(i >= 0 ? warriors[i].count : 0) + ",\"q\":[";
    if (i >= 0) {
      for (int k = 0; k < warriors[i].count; k++) {
        s += (k ? "," : "") + String(warriors[i].queue[(warriors[i].head + k) % MAX_PROC]);
      }
    }
    s += "]}";
  }
  s += "]}";
  server.send(200, "application/json", s);
}

void handleCmd() {
  String c = server.arg("c");
  if (c == "new") {
    newBattle();
  } else if (c == "run") {
    if (winner < 0 && fighters > 0) {
      running = !running;
    }
  } else if (c == "clear") {
    for (int id = 1; id <= PLAYERS; id++) {
      hasEntry[id] = false;
    }
    fighters = 0;
    running = false;
    clearCore();
  } else if (c == "speed") {
    speed = constrain(server.arg("v").toInt(), 1, 2000);
  }
  server.send(200, "text/plain", "ok");
}

// Place of the player in the battle, -1 if it is not fighting now
int fighterIndex(int id) {
  for (int i = 0; i < fighters; i++) {
    if (warriors[i].id == id) {
      return i;
    }
  }
  return -1;
}

int wrap(int x) {
  x = x % CORE_SIZE;
  return x < 0 ? x + CORE_SIZE : x;
}

int signedValue(int v) {
  return v > CORE_SIZE / 2 ? v - CORE_SIZE : v;
}
