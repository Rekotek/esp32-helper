// Lesson 19: answer key - player with a library of warriors and the result on the RGB LED
// B - next warrior from the library, A - send it to the arbiter
#include <WiFi.h>
#include <esp_now.h>
#include <GyverOLED.h>

#define MY_ID 1  // YOUR BOARD NUMBER: 1, 2, 3 or 4
#define BTN_A 43
#define BTN_B 44
#define RGB_PIN 48

#define CORE_SIZE 800  // must be the same as on the arbiter
#define MAX_LEN 20

#define KIND_WARRIOR 1
#define KIND_ACK 2
#define KIND_RESULT 3

const char* IMP[] = {
  "MOV 0, 1"
};
const char* DWARF[] = {
  "ADD #4, 3",
  "MOV 2, @2",
  "JMP -2",
  "DAT #0"
};
const char* GATE[] = {
  "MOV 2, -1  ; keeps a bomb in the cell just before itself",
  "JMP -1",
  "DAT #0"
};

#define COUNT(a) (sizeof(a) / sizeof(a[0]))

struct Entry {
  const char* name;
  const char** lines;
  int n;
};

Entry library[] = {
  {"Imp", IMP, COUNT(IMP)},
  {"Dwarf", DWARF, COUNT(DWARF)},
  {"Gate", GATE, COUNT(GATE)}
};
#define LIBRARY_SIZE COUNT(library)

enum Opcode { DAT, MOV, ADD, SUB, JMP, JMZ, JMN, DJN, CMP, SPL };
enum Mode { IMM, DIR, IND };  // #  $  @
const char* OP_NAMES[] = {"DAT", "MOV", "ADD", "SUB", "JMP", "JMZ", "JMN", "DJN", "CMP", "SPL"};
const char MODE_CHARS[] = "#$@";

struct Cell {
  uint8_t op, ma, mb;
  int16_t a, b;
};

const Cell EMPTY = {DAT, DIR, DIR, 0, 0};

// Both structs must be the same on all boards and on the arbiter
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

uint8_t broadcastAddr[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
WarriorMsg myWarrior;
bool compiled = false;
volatile bool gotMessage = false;
ArbiterMsg incoming;
bool aDown = false;
bool bDown = false;
int choice = 1;
char myName[13];

void setup() {
  Serial.begin(115200);
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  oled.init(8, 9);
  WiFi.mode(WIFI_STA);
  WiFi.setChannel(1);  // the arbiter's access point works on channel 1
  if (esp_now_init() != ESP_OK) {
    Serial.println("Ошибка ESP-NOW");
  }
  esp_now_register_recv_cb(onReceive);
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, broadcastAddr, 6);
  peer.channel = 0;
  peer.encrypt = false;
  esp_now_add_peer(&peer);

  chooseWarrior();
}

void loop() {
  if (clicked(BTN_B, bDown)) {
    choice = (choice + 1) % LIBRARY_SIZE;
    chooseWarrior();
  }
  if (clicked(BTN_A, aDown) && compiled) {
    esp_now_send(broadcastAddr, (uint8_t*)&myWarrior, sizeof(myWarrior));
    rgbLedWrite(RGB_PIN, 0, 0, 0);
    showText(myName, "Отправлен...");
    Serial.println("Боец отправлен арбитру");
  }
  if (gotMessage) {
    gotMessage = false;
    handleMessage();
  }
}

void handleMessage() {
  char line[48];
  if (incoming.kind == KIND_ACK && incoming.player == MY_ID) {
    showText(myName, "Принят арбитром");
  } else if (incoming.kind == KIND_RESULT) {
    if (incoming.player == 0) {
      snprintf(line, sizeof(line), "Бой %d: ничья", incoming.battle);
      rgbLedWrite(RGB_PIN, 30, 20, 0);
    } else if (incoming.player == MY_ID) {
      snprintf(line, sizeof(line), "Бой %d: я победил!", incoming.battle);
      rgbLedWrite(RGB_PIN, 0, 30, 0);
    } else {
      snprintf(line, sizeof(line), "Бой %d: победил %d", incoming.battle, incoming.player);
      rgbLedWrite(RGB_PIN, 30, 0, 0);
    }
    showText(myName, line);
    Serial.println(line);
  }
}

// Called automatically when a message arrives. Only copy it and set the flag!
void onReceive(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
  if (len != sizeof(ArbiterMsg)) {
    return;  // not from the arbiter: other players send WarriorMsg
  }
  memcpy(&incoming, data, sizeof(ArbiterMsg));
  gotMessage = true;
}

// Compiles the chosen warrior from the library and shows it on the OLED
void chooseWarrior() {
  snprintf(myName, sizeof(myName), "%s-%d", library[choice].name, MY_ID);
  compiled = compileWarrior(library[choice].lines, library[choice].n);
  rgbLedWrite(RGB_PIN, 0, 0, 0);
  if (compiled) {
    char line[48];
    snprintf(line, sizeof(line), "Команд: %d. A - в бой", myWarrior.len);
    showText(myName, line);
  }
}

bool compileWarrior(const char* lines[], int n) {
  memset(&myWarrior, 0, sizeof(myWarrior));
  myWarrior.kind = KIND_WARRIOR;
  myWarrior.from = MY_ID;
  strncpy(myWarrior.name, myName, sizeof(myWarrior.name) - 1);
  Serial.printf("Боец %s:\n", myName);
  for (int k = 0; k < n; k++) {
    Cell c;
    int result = parseLine(lines[k], c);
    if (result < 0) {
      char line[48];
      snprintf(line, sizeof(line), "Ошибка в строке %d", k + 1);
      showText(line, lines[k]);
      Serial.printf("Строка %d: не понял \"%s\"\n", k + 1, lines[k]);
      return false;
    }
    if (result == 0) {
      continue;
    }
    if (myWarrior.len == MAX_LEN) {
      showText("Слишком длинный", "не больше 20 команд");
      return false;
    }
    myWarrior.code[myWarrior.len] = c;
    Serial.printf("%2d  %s %c%d, %c%d\n", myWarrior.len, OP_NAMES[c.op], MODE_CHARS[c.ma], signedValue(c.a),
                  MODE_CHARS[c.mb], signedValue(c.b));
    myWarrior.len++;
  }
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


int signedValue(int v) {
  return v > CORE_SIZE / 2 ? v - CORE_SIZE : v;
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
