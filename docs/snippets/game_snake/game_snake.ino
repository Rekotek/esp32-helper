// "Snake" on the 8x8 matrix: A turns left, B turns right
// Eat the dots and grow. Hitting a wall or yourself ends the game.
#include <GyverOLED.h>
#include <MD_MAX72xx.h>

#define BTN_A 43
#define BTN_B 44
#define CS_PIN 10
#define DATA_PIN 11
#define CLK_PIN 12
#define MAX_LEN 64
#define START_MS 450
#define MIN_MS 150

GyverOLED<SSD1306_128x32, OLED_BUFFER> oled;
MD_MAX72XX mx(MD_MAX72XX::GENERIC_HW, DATA_PIN, CLK_PIN, CS_PIN, 1);

// Directions: 0 up, 1 right, 2 down, 3 left. Column 0 is on the right, so "right" is x - 1
int dx[4] = {0, -1, 0, 1};
int dy[4] = {-1, 0, 1, 0};

int snakeX[MAX_LEN];
int snakeY[MAX_LEN];  // [0] is the head
int len = 0;
int dir = 1;
int nextDir = 1;
int foodX = 0;
int foodY = 0;
int stepMs = START_MS;
unsigned long lastStep = 0;
bool alive = false;
bool wasA = false;
bool wasB = false;

void setup() {
  pinMode(BTN_A, INPUT_PULLUP);
  pinMode(BTN_B, INPUT_PULLUP);
  oled.init(8, 9);
  mx.begin();
  mx.control(MD_MAX72XX::INTENSITY, 2);
  mx.control(MD_MAX72XX::UPDATE, MD_MAX72XX::OFF);
  showText("Змейка", "A или B = старт");
}

void loop() {
  bool a = digitalRead(BTN_A) == LOW;
  bool b = digitalRead(BTN_B) == LOW;
  if ((a && !wasA) || (b && !wasB)) {
    if (!alive) {
      startGame();
    } else if (a) {
      nextDir = (dir + 3) % 4;  // turn from the current direction, so two fast presses never make a U-turn
    } else {
      nextDir = (dir + 1) % 4;
    }
  }
  wasA = a;
  wasB = b;
  if (alive && millis() - lastStep > stepMs) {
    lastStep = millis();
    step();
  }
  delay(5);
}

void startGame() {
  len = 3;
  for (int i = 0; i < len; i++) {
    snakeX[i] = 4 + i;  // head at column 4, the body to its left
    snakeY[i] = 4;
  }
  dir = 1;
  nextDir = 1;
  stepMs = START_MS;
  alive = true;
  placeFood();
  showScore();
  draw();
}

void step() {
  dir = nextDir;
  int nx = snakeX[0] + dx[dir];
  int ny = snakeY[0] + dy[dir];
  if (nx < 0 || nx > 7 || ny < 0 || ny > 7 || isSnake(nx, ny)) {
    gameOver();
    return;
  }
  bool ate = nx == foodX && ny == foodY;
  if (ate) {
    len++;
  }
  for (int i = len - 1; i > 0; i--) {
    snakeX[i] = snakeX[i - 1];
    snakeY[i] = snakeY[i - 1];
  }
  snakeX[0] = nx;
  snakeY[0] = ny;
  if (ate) {
    if (len == MAX_LEN) {
      alive = false;
      showText("Победа!", "Поле заполнено");
      return;
    }
    placeFood();
    stepMs = max(MIN_MS, stepMs - 15);
    showScore();
  }
  draw();
}

bool isSnake(int x, int y) {
  for (int i = 0; i < len; i++) {
    if (snakeX[i] == x && snakeY[i] == y) {
      return true;
    }
  }
  return false;
}

void placeFood() {
  foodX = random(0, 8);
  foodY = random(0, 8);
  while (isSnake(foodX, foodY)) {
    foodX = random(0, 8);
    foodY = random(0, 8);
  }
}

void draw() {
  mx.clear();
  for (int i = 0; i < len; i++) {
    mx.setPoint(snakeY[i], snakeX[i], true);
  }
  mx.setPoint(foodY, foodX, true);
  mx.update();
}

void gameOver() {
  alive = false;
  for (int i = 0; i < 3; i++) {
    mx.control(MD_MAX72XX::TEST, MD_MAX72XX::ON);
    delay(150);
    mx.control(MD_MAX72XX::TEST, MD_MAX72XX::OFF);
    delay(150);
  }
  oled.clear();
  oled.setCursorXY(0, 4);
  oled.print("Длина: ");
  oled.print(len);
  oled.setCursorXY(0, 20);
  oled.print("A или B = ещё раз");
  oled.update();
}

void showScore() {
  oled.clear();
  oled.setScale(2);
  oled.setCursorXY(0, 8);
  oled.print("Длина ");
  oled.print(len);
  oled.setScale(1);
  oled.update();
}

void showText(const char* line1, const char* line2) {
  oled.clear();
  oled.setCursorXY(0, 4);
  oled.print(line1);
  oled.setCursorXY(0, 20);
  oled.print(line2);
  oled.update();
}
