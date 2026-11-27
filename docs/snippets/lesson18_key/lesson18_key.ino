// Lesson 18: answer key - a tournament of 10 battles with the score on the OLED
// A - start / pause, B - one step on pause, potentiometer - speed (turned to the end = as fast as possible)
#include <GyverOLED.h>
#include <MD_MAX72xx.h>

#define BTN_A 43
#define BTN_B 44
#define POT_PIN 1
#define RGB_PIN 48
#define CS_PIN 10
#define DATA_PIN 11
#define CLK_PIN 12

#define CORE_SIZE 64
#define MAX_LEN 16
#define MIN_DIST 16
#define MAX_PROC 16
#define MAX_CYCLES 1000
#define ROUNDS 10

#define NAME_1 "Imp"
#define NAME_2 "Dwarf"

// One instruction per line. Numbers are distances counted from the line itself
const char* WARRIOR_1[] = {
  "MOV 0, 1"
};
const char* WARRIOR_2[] = {
  "ADD #4, 3",
  "MOV 2, @2",
  "JMP -2",
  "DAT #0"
};

enum Opcode { DAT, MOV, ADD, SUB, JMP, JMZ, JMN, DJN, CMP, SPL };
enum Mode { IMM, DIR, IND };  // #  $  @
const char* OP_NAMES[] = {"DAT", "MOV", "ADD", "SUB", "JMP", "JMZ", "JMN", "DJN", "CMP", "SPL"};
const char MODE_CHARS[] = "#$@";

struct Cell {
  uint8_t op, ma, mb;
  int16_t a, b;
};

// Process queue of one warrior: addresses of its next instructions, oldest first
struct Warrior {
  uint16_t queue[MAX_PROC];
  uint8_t head;
  uint8_t count;
};

const Cell EMPTY = {DAT, DIR, DIR, 0, 0};

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
MD_MAX72XX mx(MD_MAX72XX::GENERIC_HW, DATA_PIN, CLK_PIN, CS_PIN, 1);

Cell core[CORE_SIZE];
uint8_t owner[CORE_SIZE];  // who wrote the cell last: 0 nobody, 1 or 2
Warrior warriors[2];
int cycle = 0;
int winner = -1;  // -1 battle goes on, 0 draw, 1 or 2
int scores[3] = {0, 0, 0};  // draws, wins of 1, wins of 2
int battleNo = 0;
int firstMover = 0;  // who moves first in this battle: changes every battle
unsigned long endedAt = 0;
bool running = false;
bool aDown = false;
bool bDown = false;
unsigned long lastCycleAt = 0;
unsigned long lastDraw = 0;
unsigned long lastStatus = 0;

void setup() {
  Serial.begin(115200);
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  oled.init(8, 9);
  mx.begin();
  mx.control(MD_MAX72XX::INTENSITY, 2);
  newTournament();
}

void loop() {
  if (clicked(BTN_A, aDown)) {
    if (winner >= 0 && battleNo == ROUNDS) {
      newTournament();
    } else if (winner < 0) {
      running = !running;
      showStatus();
    }
  }
  if (clicked(BTN_B, bDown)) {
    if (winner < 0 && !running) {
      doCycle(true);
      showStatus();
    }
  }

  unsigned long period = map(analogRead(POT_PIN), 0, 4095, 1000, 0);
  if (running && winner < 0 && millis() - lastCycleAt >= period) {
    lastCycleAt = millis();
    if (period == 0) {
      for (int k = 0; k < 50 && winner < 0; k++) {
        doCycle(false);
      }
    } else {
      doCycle(period >= 300);
    }
  }
  // Next battle of the tournament starts by itself after a short pause
  if (winner >= 0 && battleNo < ROUNDS && millis() - endedAt > 1500) {
    newBattle();
    running = true;
  }
  if (millis() - lastDraw >= 50) {
    lastDraw = millis();
    drawCore();
  }
  if (running && millis() - lastStatus >= 300) {
    lastStatus = millis();
    showStatus();
  }
}

void newTournament() {
  for (int k = 0; k < 3; k++) {
    scores[k] = 0;
  }
  battleNo = 0;
  newBattle();
}

void newBattle() {
  for (int i = 0; i < CORE_SIZE; i++) {
    core[i] = EMPTY;
    owner[i] = 0;
  }
  int pos1 = random(CORE_SIZE);
  int pos2 = wrap(pos1 + MIN_DIST + random(CORE_SIZE - 2 * MIN_DIST + 1));
  bool ok1 = loadWarrior(0, WARRIOR_1, sizeof(WARRIOR_1) / sizeof(WARRIOR_1[0]), pos1);
  bool ok2 = loadWarrior(1, WARRIOR_2, sizeof(WARRIOR_2) / sizeof(WARRIOR_2[0]), pos2);
  if (!ok1 || !ok2) {
    showText("Ошибка в бойце", "см. монитор порта");
    while (true) {
      delay(100);
    }
  }
  cycle = 0;
  winner = -1;
  running = false;
  firstMover = battleNo % 2;
  rgbLedWrite(RGB_PIN, 0, 0, 0);
  Serial.printf("Бой %d: %s с адреса %d, %s с адреса %d\n", battleNo + 1, NAME_1, pos1, NAME_2, pos2);
  showStatus();
}

// One cycle: every live warrior executes one instruction of its oldest process
void doCycle(bool trace) {
  for (int k = 0; k < 2; k++) {
    int i = (firstMover + k) % 2;
    if (warriors[i].count > 0) {
      if (trace) {
        printTrace(i, warriors[i].queue[warriors[i].head]);
      }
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
      owner[addrB] = i + 1;
      break;
    case ADD:
    case SUB:
      if (ir.ma == IMM) {
        core[addrB].b = wrap(ir.op == ADD ? cellB.b + ir.a : cellB.b - ir.a);
      } else {
        core[addrB].a = wrap(ir.op == ADD ? cellB.a + cellA.a : cellB.a - cellA.a);
        core[addrB].b = wrap(ir.op == ADD ? cellB.b + cellA.b : cellB.b - cellA.b);
      }
      owner[addrB] = i + 1;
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
      owner[addrB] = i + 1;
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

void checkEnd() {
  bool alive1 = warriors[0].count > 0;
  bool alive2 = warriors[1].count > 0;
  if (alive1 && alive2 && cycle < MAX_CYCLES) {
    return;
  }
  if (alive1 && !alive2) {
    winner = 1;
    rgbLedWrite(RGB_PIN, 30, 0, 0);
  } else if (alive2 && !alive1) {
    winner = 2;
    rgbLedWrite(RGB_PIN, 0, 0, 30);
  } else {
    winner = 0;
    rgbLedWrite(RGB_PIN, 30, 20, 0);
  }
  scores[winner]++;
  battleNo++;
  endedAt = millis();
  if (battleNo == ROUNDS) {
    running = false;
  }
  Serial.printf("Бой окончен на цикле %d. %s\n", cycle,
                winner == 0 ? "Ничья" : (winner == 1 ? "Победил " NAME_1 : "Победил " NAME_2));
  showStatus();
}

bool loadWarrior(int i, const char* lines[], int n, int pos) {
  int len = 0;
  for (int k = 0; k < n; k++) {
    Cell c;
    int result = parseLine(lines[k], c);
    if (result < 0) {
      Serial.printf("Боец %d, строка %d: не понял \"%s\"\n", i + 1, k + 1, lines[k]);
      return false;
    }
    if (result == 0) {
      continue;
    }
    if (len == MAX_LEN) {
      Serial.printf("Боец %d длиннее %d команд\n", i + 1, MAX_LEN);
      return false;
    }
    core[wrap(pos + len)] = c;
    owner[wrap(pos + len)] = i + 1;
    len++;
  }
  warriors[i].head = 0;
  warriors[i].count = 0;
  pushProcess(i, pos);
  return true;
}

// Returns 1 for an instruction, 0 for an empty line or a comment, -1 for an error
int parseLine(const char* s, Cell& c) {
  s = skipSpaces(s);
  if (*s == 0 || *s == ';') {
    return 0;
  }
  char name[4] = {0, 0, 0, 0};
  for (int k = 0; k < 3; k++) {
    if (!isalpha(s[k])) {
      return -1;
    }
    name[k] = toupper(s[k]);
  }
  s = s + 3;
  int op = -1;
  for (int k = 0; k < 10; k++) {
    if (strcmp(name, OP_NAMES[k]) == 0) {
      op = k;
    }
  }
  if (op < 0) {
    return -1;
  }
  c = EMPTY;
  c.op = op;

  uint8_t m1, m2;
  int v1, v2;
  int operands = 0;
  s = skipSpaces(s);
  if (*s != 0 && *s != ';') {
    if (!parseOperand(s, m1, v1)) {
      return -1;
    }
    operands = 1;
    s = skipSpaces(s);
    if (*s == ',') {
      s++;
      if (!parseOperand(s, m2, v2)) {
        return -1;
      }
      operands = 2;
      s = skipSpaces(s);
    }
  }
  if (*s != 0 && *s != ';') {
    return -1;
  }
  // DAT with one number keeps it in the B field, JMP and SPL in the A field
  if (operands == 2 || (operands == 1 && op != DAT)) {
    c.ma = m1;
    c.a = wrap(v1);
  }
  if (operands == 2) {
    c.mb = m2;
    c.b = wrap(v2);
  } else if (operands == 1 && op == DAT) {
    c.mb = m1;
    c.b = wrap(v1);
  }
  return 1;
}

bool parseOperand(const char*& s, uint8_t& mode, int& value) {
  s = skipSpaces(s);
  mode = DIR;
  if (*s == '#') {
    mode = IMM;
    s++;
  } else if (*s == '@') {
    mode = IND;
    s++;
  } else if (*s == '$') {
    s++;
  }
  char* end;
  value = strtol(s, &end, 10);
  if (end == s) {
    return false;
  }
  s = end;
  return true;
}

const char* skipSpaces(const char* s) {
  while (*s == ' ' || *s == '\t') {
    s++;
  }
  return s;
}

int wrap(int x) {
  x = x % CORE_SIZE;
  return x < 0 ? x + CORE_SIZE : x;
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

// Numbers above half of the core are shown as negative: 63 is the same as -1
int signedValue(int v) {
  return v > CORE_SIZE / 2 ? v - CORE_SIZE : v;
}

void printTrace(int i, int pc) {
  Cell c = core[pc];
  Serial.printf("цикл %4d  %-5s [%2d]  %s %c%d, %c%d   процессов: %d\n", cycle,
                i == 0 ? NAME_1 : NAME_2, pc, OP_NAMES[c.op], MODE_CHARS[c.ma], signedValue(c.a),
                MODE_CHARS[c.mb], signedValue(c.b), warriors[i].count);
}

// Cells of warrior 1 are lit, cells of warrior 2 blink
void drawCore() {
  bool blinkOn = (millis() / 250) % 2 == 0;
  mx.control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  for (int i = 0; i < CORE_SIZE; i++) {
    bool on = owner[i] == 1 || (owner[i] == 2 && blinkOn);
    mx.setPoint(i / 8, i % 8, on);
  }
  mx.control(MD_MAX72XX::UPDATE, MD_MAX72XX::ON);
}

void showStatus() {
  char line1[48];
  char line2[48];
  bool finished = winner >= 0 && battleNo == ROUNDS;
  snprintf(line2, sizeof(line2), "%s %d %s %d =%d", NAME_1, scores[1], NAME_2, scores[2], scores[0]);
  if (finished) {
    snprintf(line1, sizeof(line1), "Итог %s %d %s %d", NAME_1, scores[1], NAME_2, scores[2]);
    snprintf(line2, sizeof(line2), "Ничьих %d. A - снова", scores[0]);
  } else if (winner >= 0) {
    snprintf(line1, sizeof(line1), "Бой %d: %s", battleNo,
             winner == 0 ? "ничья" : (winner == 1 ? "победил " NAME_1 : "победил " NAME_2));
  } else {
    snprintf(line1, sizeof(line1), "Бой %d/%d цикл %d %s", battleNo + 1, ROUNDS, cycle, running ? ">" : "||");
  }
  showText(line1, line2);
}

void showText(const char* line1, const char* line2) {
  oled.clear();
  oled.setScale(1);
  oled.setCursorXY(0, 4);
  oled.print(line1);
  oled.setCursorXY(0, 20);
  oled.print(line2);
  oled.update();
}

bool clicked(int pin, bool& wasDown) {
  bool down = digitalRead(pin) == LOW;
  bool click = down && !wasDown;
  wasDown = down;
  if (click) {
    delay(30);  // bounce
  }
  return click;
}
