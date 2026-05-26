#include <Arduino.h>
#include <M5Unified.h>

namespace {

constexpr int kMaxDrops = 7;
constexpr float kPi = 3.14159265f;

enum Direction {
  DIR_UP,
  DIR_RIGHT,
  DIR_DOWN,
  DIR_LEFT
};

struct Drop {
  float x;
  float y;
  float speed;
  uint8_t kind;
  bool alive;
};

struct Spark {
  float x;
  float y;
  float vx;
  float vy;
  uint8_t life;
  uint16_t color;
};

M5Canvas canvas(&M5.Display);
Drop drops[kMaxDrops];
Spark sparks[16];

int screenW = 0;
int screenH = 0;
float frogX = 0;
float frogY = 0;
float imuNeutralX = 0.0f;
float imuNeutralY = 0.0f;
Direction frogDir = DIR_UP;

int score = 0;
int dreamEnergy = 5;
int combo = 0;
int bestCombo = 0;
int missedSinceDamage = 0;

bool tongueActive = false;
uint32_t tongueStartMs = 0;
uint32_t lastSpawnMs = 0;
uint32_t nextSpawnDelay = 900;
uint32_t gameOverMs = 0;
uint32_t titleStartMs = 0;
bool titleActive = true;
uint32_t nextCroakToneMs = 0;
uint8_t croakToneIndex = 0;
bool croakPlaying = false;

uint16_t bgTop;
uint16_t bgBottom;
uint16_t frogBody;
uint16_t frogBelly;
uint16_t frogCheek;
uint16_t dreamCyan;
uint16_t dreamPink;
uint16_t dreamYellow;
uint16_t dreamPurple;

uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return M5.Display.color565(r, g, b);
}

float clampf(float value, float low, float high) {
  if (value < low) return low;
  if (value > high) return high;
  return value;
}

int signForDirX(Direction dir) {
  if (dir == DIR_RIGHT) return 1;
  if (dir == DIR_LEFT) return -1;
  return 0;
}

int signForDirY(Direction dir) {
  if (dir == DIR_DOWN) return 1;
  if (dir == DIR_UP) return -1;
  return 0;
}

float frogSpeedBoost() {
  if (combo >= 10) return 1.9f;
  if (combo >= 7) return 1.65f;
  if (combo >= 5) return 1.4f;
  if (combo >= 3) return 1.2f;
  return 1.0f;
}

void calibrateTiltNeutral() {
  float ax = 0.0f;
  float ay = 0.0f;
  float az = 0.0f;
  if (M5.Imu.isEnabled() && M5.Imu.getAccel(&ax, &ay, &az)) {
    imuNeutralX = ax;
    imuNeutralY = ay;
  } else {
    imuNeutralX = 0.0f;
    imuNeutralY = 0.0f;
  }
}

void startTitle() {
  titleStartMs = millis();
  titleActive = true;
  tongueActive = false;
  croakPlaying = false;
}

void playCroak() {
  croakPlaying = true;
  croakToneIndex = 0;
  nextCroakToneMs = 0;
}

void updateCroak() {
  if (!croakPlaying) return;

  static constexpr int kCroakFreqs[] = {260, 232, 248, 0, 220, 198, 214};
  static constexpr uint8_t kCroakDurations[] = {42, 42, 52, 42, 46, 46, 58};
  static constexpr uint8_t kCroakSteps = sizeof(kCroakFreqs) / sizeof(kCroakFreqs[0]);

  uint32_t now = millis();
  if (now < nextCroakToneMs) return;

  if (croakToneIndex >= kCroakSteps) {
    croakPlaying = false;
    return;
  }

  int freq = kCroakFreqs[croakToneIndex];
  uint8_t duration = kCroakDurations[croakToneIndex];
  if (freq > 0) {
    M5.Speaker.tone(freq, duration);
  }
  nextCroakToneMs = now + duration + 18;
  croakToneIndex++;
}

void playNibble() {
  M5.Speaker.tone(680, 35);
  delay(8);
  M5.Speaker.tone(940, 45);
  delay(8);
  M5.Speaker.tone(1240, 55);
}

void playMiss() {
  M5.Speaker.tone(170, 70);
}

void resetDrop(Drop& drop, bool startAbove) {
  drop.x = random(14, max(15, screenW - 14));
  drop.y = startAbove ? random(-90, -14) : random(0, max(1, screenH / 2));
  drop.speed = random(45, 95) / 100.0f;
  drop.kind = random(0, 3);
  drop.alive = true;
}

void spawnDrop() {
  for (auto& drop : drops) {
    if (!drop.alive) {
      resetDrop(drop, true);
      return;
    }
  }
}

void resetGame() {
  score = 0;
  dreamEnergy = 5;
  combo = 0;
  bestCombo = 0;
  missedSinceDamage = 0;
  gameOverMs = 0;
  frogX = screenW * 0.5f;
  frogY = screenH * 0.68f;
  frogDir = DIR_UP;
  calibrateTiltNeutral();
  tongueActive = false;
  lastSpawnMs = millis();
  nextSpawnDelay = 700;

  for (auto& drop : drops) {
    drop.alive = false;
  }
  for (int i = 0; i < 4; ++i) {
    resetDrop(drops[i], i != 0);
  }
  for (auto& spark : sparks) {
    spark.life = 0;
  }
}

void emitSparkles(float x, float y, uint16_t color) {
  for (auto& spark : sparks) {
    if (spark.life == 0) {
      float angle = random(0, 628) / 100.0f;
      float speed = random(10, 34) / 10.0f;
      spark.x = x;
      spark.y = y;
      spark.vx = cosf(angle) * speed;
      spark.vy = sinf(angle) * speed;
      spark.life = random(8, 18);
      spark.color = color;
    }
  }
}

void drawGradientBackground() {
  for (int y = 0; y < screenH; ++y) {
    uint8_t mix = static_cast<uint8_t>((y * 255) / max(1, screenH - 1));
    uint8_t r = 11 + (18 * mix) / 255;
    uint8_t g = 20 + (36 * mix) / 255;
    uint8_t b = 46 + (58 * mix) / 255;
    canvas.drawFastHLine(0, y, screenW, rgb(r, g, b));
  }

  for (int i = 0; i < 24; ++i) {
    int x = (i * 37 + 19) % screenW;
    int y = (i * 23 + 11) % max(1, screenH - 26);
    uint16_t color = (i % 3 == 0) ? dreamYellow : rgb(124, 214, 255);
    canvas.drawPixel(x, y, color);
    if (i % 5 == 0) canvas.drawPixel(x + 1, y, color);
  }

  canvas.fillEllipse(screenW / 2, screenH + 12, screenW / 2 + 20, 25, rgb(19, 83, 91));
  canvas.drawFastHLine(0, screenH - 18, screenW, rgb(55, 145, 145));
}

void drawStar(int cx, int cy, uint16_t color) {
  canvas.fillTriangle(cx, cy - 7, cx - 3, cy, cx + 3, cy, color);
  canvas.fillTriangle(cx, cy + 7, cx - 3, cy, cx + 3, cy, color);
  canvas.fillTriangle(cx - 7, cy, cx, cy - 3, cx, cy + 3, color);
  canvas.fillTriangle(cx + 7, cy, cx, cy - 3, cx, cy + 3, color);
  canvas.fillCircle(cx, cy, 3, rgb(255, 245, 174));
}

void drawTinyPixelFrog(int x, int y) {
  constexpr int s = 2;
  auto block = [&](int gx, int gy, int w, int h, uint16_t color) {
    canvas.fillRect(x + gx * s, y + gy * s, w * s, h * s, color);
  };

  uint16_t outline = rgb(37, 91, 73);
  uint16_t eyeDark = rgb(23, 31, 42);
  block(-5, -4, 10, 1, outline);
  block(-6, -3, 12, 1, outline);
  block(-7, -2, 14, 6, outline);
  block(-6, 4, 12, 2, outline);
  block(-5, -3, 10, 1, frogBody);
  block(-6, -2, 12, 5, frogBody);
  block(-5, 3, 10, 2, frogBody);
  block(-5, -6, 3, 3, outline);
  block(2, -6, 3, 3, outline);
  block(-4, -5, 2, 2, TFT_WHITE);
  block(2, -5, 2, 2, TFT_WHITE);
  block(-3, -4, 1, 1, eyeDark);
  block(3, -4, 1, 1, eyeDark);
  block(-3, 1, 6, 2, frogBelly);
  block(-6, 0, 2, 1, frogCheek);
  block(4, 0, 2, 1, frogCheek);
}

void drawDropShape(const Drop& drop) {
  int x = static_cast<int>(drop.x);
  int y = static_cast<int>(drop.y);

  if (drop.kind == 0) {
    canvas.fillCircle(x, y + 2, 6, dreamCyan);
    canvas.fillTriangle(x, y - 8, x - 5, y + 1, x + 5, y + 1, dreamCyan);
    canvas.drawPixel(x + 2, y - 1, rgb(236, 255, 255));
  } else if (drop.kind == 1) {
    drawStar(x, y, dreamYellow);
  } else {
    canvas.fillRoundRect(x - 7, y - 5, 14, 12, 5, dreamPurple);
    canvas.fillCircle(x - 3, y - 6, 3, rgb(237, 204, 255));
    canvas.drawFastHLine(x - 4, y + 2, 8, rgb(139, 95, 210));
  }
}

void drawFrog() {
  int x = static_cast<int>(frogX);
  int y = static_cast<int>(frogY);
  int dx = signForDirX(frogDir);
  int dy = signForDirY(frogDir);

  constexpr int s = 3;
  auto block = [&](int gx, int gy, int w, int h, uint16_t color) {
    canvas.fillRect(x + gx * s, y + gy * s, w * s, h * s, color);
  };

  uint16_t outline = rgb(37, 91, 73);
  uint16_t eyeDark = rgb(23, 31, 42);
  uint16_t shine = rgb(232, 255, 249);

  // Chunky pixel silhouette.
  block(-5, -4, 10, 1, outline);
  block(-6, -3, 12, 1, outline);
  block(-7, -2, 14, 6, outline);
  block(-6, 4, 12, 2, outline);
  block(-4, 6, 3, 1, outline);
  block(1, 6, 3, 1, outline);

  block(-5, -3, 10, 1, frogBody);
  block(-6, -2, 12, 5, frogBody);
  block(-5, 3, 10, 2, frogBody);
  block(-4, 5, 3, 1, frogBody);
  block(1, 5, 3, 1, frogBody);

  // Pixel eye bumps.
  block(-5, -6, 3, 3, outline);
  block(2, -6, 3, 3, outline);
  block(-4, -5, 2, 2, TFT_WHITE);
  block(2, -5, 2, 2, TFT_WHITE);

  int pupilX = 0;
  int pupilY = 0;
  if (frogDir == DIR_LEFT) pupilX = -1;
  if (frogDir == DIR_RIGHT) pupilX = 1;
  if (frogDir == DIR_UP) pupilY = -1;
  if (frogDir == DIR_DOWN) pupilY = 1;
  block(-3 + pupilX, -4 + pupilY, 1, 1, eyeDark);
  block(3 + pupilX, -4 + pupilY, 1, 1, eyeDark);
  block(-4, -5, 1, 1, shine);

  block(-3, 1, 6, 3, frogBelly);
  block(-6, 0, 2, 1, frogCheek);
  block(4, 0, 2, 1, frogCheek);

  int mouthGX = dx;
  int mouthGY = 1 + dy;
  if (frogDir == DIR_LEFT || frogDir == DIR_RIGHT) {
    mouthGX = dx * 2;
    mouthGY = 1;
    block(mouthGX, mouthGY, 1, 2, eyeDark);
  } else {
    block(-2 + mouthGX, mouthGY, 4, 1, eyeDark);
  }
}

void drawTongue(float progress, bool rainbow) {
  int dx = signForDirX(frogDir);
  int dy = signForDirY(frogDir);
  int baseX = static_cast<int>(frogX + dx * 15);
  int baseY = static_cast<int>(frogY + dy * 15);
  if (frogDir == DIR_UP) baseY = frogY - 10;
  if (frogDir == DIR_DOWN) baseY = frogY + 16;
  if (frogDir == DIR_LEFT || frogDir == DIR_RIGHT) baseY = frogY + 2;

  int maxLen = rainbow ? 82 : 58;
  int len = static_cast<int>(maxLen * progress);
  int tipX = baseX + dx * len;
  int tipY = baseY + dy * len;

  uint16_t tongueColor = rainbow ? rgb(255, 205, 88) : dreamPink;
  canvas.drawWideLine(baseX, baseY, tipX, tipY, 5, tongueColor);
  canvas.fillCircle(tipX, tipY, rainbow ? 6 : 5, rainbow ? rgb(122, 247, 190) : rgb(255, 130, 182));
}

bool tongueHit(const Drop& drop, float progress, bool rainbow) {
  if (!tongueActive || !drop.alive) return false;

  int dx = signForDirX(frogDir);
  int dy = signForDirY(frogDir);
  int maxLen = rainbow ? 82 : 58;
  float len = maxLen * progress;
  float baseX = frogX + dx * 15;
  float baseY = frogY + dy * 15;
  if (frogDir == DIR_UP) baseY = frogY - 10;
  if (frogDir == DIR_DOWN) baseY = frogY + 16;
  if (frogDir == DIR_LEFT || frogDir == DIR_RIGHT) baseY = frogY + 2;

  float localX = drop.x - baseX;
  float localY = drop.y - baseY;
  float along = localX * dx + localY * dy;
  float side = fabsf(localX * dy - localY * dx);
  return along >= -4 && along <= len + 8 && side <= 11;
}

void updateInput() {
  M5.update();
  updateCroak();

  if (titleActive) {
    if (M5.BtnA.wasPressed() || M5.BtnB.wasPressed() || millis() - titleStartMs > 2300) {
      titleActive = false;
      resetGame();
    }
    return;
  }

  float ax = 0.0f;
  float ay = 0.0f;
  float az = 0.0f;
  if (M5.Imu.isEnabled() && M5.Imu.getAccel(&ax, &ay, &az)) {
    ax -= imuNeutralX;
    ay -= imuNeutralY;

    const float threshold = 0.08f;
    float speedBoost = frogSpeedBoost();
    float moveX = fabsf(ax) > threshold ? ax : 0.0f;
    float moveY = fabsf(ay) > threshold ? ay : 0.0f;

    if (moveX != 0.0f || moveY != 0.0f) {
      if (fabsf(moveX) > fabsf(moveY)) {
        frogDir = moveX > 0 ? DIR_LEFT : DIR_RIGHT;
      } else {
        frogDir = moveY > 0 ? DIR_DOWN : DIR_UP;
      }

      frogX -= moveX * 3.8f * speedBoost;
      frogY += moveY * 2.4f * speedBoost;
    }
  }

  frogX = clampf(frogX, 25, screenW - 25);
  frogY = clampf(frogY, 39, screenH - 25);

  if ((M5.BtnA.wasPressed() || M5.BtnB.wasPressed()) && !tongueActive && gameOverMs == 0) {
    tongueActive = true;
    tongueStartMs = millis();
    playCroak();
  }

  if (gameOverMs != 0 && M5.BtnA.wasPressed()) {
    startTitle();
  }
}

void updateGame() {
  uint32_t now = millis();
  if (gameOverMs != 0) return;

  if (now - lastSpawnMs > nextSpawnDelay) {
    spawnDrop();
    lastSpawnMs = now;
    nextSpawnDelay = random(520, 1000);
  }

  for (auto& drop : drops) {
    if (!drop.alive) continue;
    drop.y += drop.speed;
    if (drop.y > screenH + 14) {
      drop.alive = false;
      combo = 0;
      missedSinceDamage++;
      if (missedSinceDamage >= 2) {
        dreamEnergy--;
        missedSinceDamage = 0;
      }
      playMiss();
      if (dreamEnergy <= 0) {
        gameOverMs = now;
      }
    }
  }

  for (auto& spark : sparks) {
    if (spark.life == 0) continue;
    spark.x += spark.vx;
    spark.y += spark.vy;
    spark.vy += 0.18f;
    spark.life--;
  }

  bool rainbow = combo >= 5;
  float tongueProgress = 0.0f;
  if (tongueActive) {
    uint32_t elapsed = now - tongueStartMs;
    if (elapsed < 150) {
      tongueProgress = elapsed / 150.0f;
    } else if (elapsed < 290) {
      tongueProgress = 1.0f - ((elapsed - 150) / 140.0f);
    } else {
      tongueActive = false;
    }
  }

  if (tongueActive) {
    for (auto& drop : drops) {
      if (tongueHit(drop, tongueProgress, rainbow)) {
        uint16_t sparkColor = drop.kind == 0 ? dreamCyan : (drop.kind == 1 ? dreamYellow : dreamPurple);
        emitSparkles(drop.x, drop.y, sparkColor);
        drop.alive = false;
        score += rainbow ? 20 : 10;
        combo++;
        if (combo > bestCombo) bestCombo = combo;
        if (combo % 7 == 0 && dreamEnergy < 5) dreamEnergy++;
        playNibble();
      }
    }
  }
}

void drawHud() {
  canvas.setTextDatum(TL_DATUM);
  canvas.setTextColor(rgb(229, 247, 255));
  canvas.setTextSize(1);
  canvas.setCursor(6, 5);
  canvas.printf("SCORE %d", score);

  int heartX = screenW - 8 - dreamEnergy * 10;
  for (int i = 0; i < dreamEnergy; ++i) {
    canvas.fillCircle(heartX + i * 10, 8, 3, dreamPink);
    canvas.fillCircle(heartX + i * 10 + 4, 8, 3, dreamPink);
    canvas.fillTriangle(heartX + i * 10 - 3, 9, heartX + i * 10 + 7, 9, heartX + i * 10 + 2, 15, dreamPink);
  }

  if (combo >= 2) {
    canvas.setTextDatum(BC_DATUM);
    canvas.setTextColor(combo >= 5 ? dreamYellow : rgb(180, 255, 226));
    canvas.drawString(combo >= 5 ? "RAINBOW TONGUE!" : "COMBO!", screenW / 2, screenH - 3);
  }
}

void drawGameOver() {
  canvas.fillRect(0, 0, screenW, screenH, rgb(12, 12, 28));
  canvas.setTextDatum(MC_DATUM);
  canvas.setTextSize(2);
  canvas.setTextColor(dreamPink);
  canvas.drawString("DREAM END", screenW / 2, screenH / 2 - 22);
  canvas.setTextSize(1);
  canvas.setTextColor(rgb(231, 248, 255));
  canvas.drawString("score " + String(score) + "  best " + String(bestCombo), screenW / 2, screenH / 2 + 3);
  canvas.drawString("press blue", screenW / 2, screenH / 2 + 22);
}

void drawTitleScreen() {
  uint32_t elapsed = millis() - titleStartMs;
  float p = clampf(elapsed / 1550.0f, 0.0f, 1.0f);

  drawGradientBackground();
  canvas.setTextDatum(MC_DATUM);
  canvas.setTextSize(2);
  canvas.setTextColor(dreamYellow);
  canvas.drawString("DREAM", screenW / 2, 24);
  canvas.setTextColor(rgb(180, 255, 226));
  canvas.drawString("FROG", screenW / 2, 43);

  int frogTitleX = screenW / 2 - 35;
  int frogTitleY = screenH / 2 + 21;
  drawTinyPixelFrog(frogTitleX, frogTitleY);

  int tongueBaseX = frogTitleX + 13;
  int tongueBaseY = frogTitleY + 3;
  int tongueLen = static_cast<int>(66 * p);
  uint16_t tongueColor = elapsed > 1200 ? dreamYellow : dreamPink;
  canvas.drawWideLine(tongueBaseX, tongueBaseY, tongueBaseX + tongueLen, tongueBaseY - 10, 4, tongueColor);
  canvas.fillCircle(tongueBaseX + tongueLen, tongueBaseY - 10, 4, tongueColor);

  drawStar(screenW / 2 + 44, screenH / 2 + 4, dreamYellow);
  if (elapsed > 1150) {
    canvas.setTextSize(1);
    canvas.setTextColor(rgb(232, 255, 249));
    canvas.drawString("catch the moon snacks", screenW / 2, screenH - 13);
  }
}

void render() {
  if (titleActive) {
    drawTitleScreen();
    canvas.pushSprite(0, 0);
    return;
  }

  if (gameOverMs != 0) {
    drawGameOver();
    canvas.pushSprite(0, 0);
    return;
  }

  drawGradientBackground();

  for (const auto& drop : drops) {
    if (drop.alive) drawDropShape(drop);
  }

  for (const auto& spark : sparks) {
    if (spark.life == 0) continue;
    canvas.fillCircle(static_cast<int>(spark.x), static_cast<int>(spark.y), 2, spark.color);
  }

  bool rainbow = combo >= 5;
  float tongueProgress = 0.0f;
  if (tongueActive) {
    uint32_t elapsed = millis() - tongueStartMs;
    if (elapsed < 150) tongueProgress = elapsed / 150.0f;
    else if (elapsed < 290) tongueProgress = 1.0f - ((elapsed - 150) / 140.0f);
    if (tongueProgress > 0.0f) drawTongue(tongueProgress, rainbow);
  }

  drawFrog();
  drawHud();
  canvas.pushSprite(0, 0);
}

void setupColors() {
  bgTop = rgb(11, 20, 46);
  bgBottom = rgb(29, 56, 104);
  frogBody = rgb(117, 231, 154);
  frogBelly = rgb(192, 251, 181);
  frogCheek = rgb(255, 143, 179);
  dreamCyan = rgb(106, 238, 238);
  dreamPink = rgb(255, 110, 174);
  dreamYellow = rgb(255, 226, 98);
  dreamPurple = rgb(194, 132, 255);
}

}  // namespace

void setup() {
  auto cfg = M5.config();
  cfg.serial_baudrate = 115200;
  cfg.output_power = true;
  cfg.internal_imu = true;
  cfg.internal_spk = true;
  cfg.fallback_board = m5::board_t::board_M5StickS3;
  M5.begin(cfg);

  M5.Display.setRotation(1);
  M5.Display.setBrightness(170);
  screenW = M5.Display.width();
  screenH = M5.Display.height();
  setupColors();

  canvas.setColorDepth(16);
  canvas.createSprite(screenW, screenH);
  canvas.setTextFont(1);

  M5.Speaker.setVolume(128);
  randomSeed(static_cast<uint32_t>(micros()) ^ static_cast<uint32_t>(esp_random()));
  resetGame();
  startTitle();
}

void loop() {
  updateInput();
  updateGame();
  render();
  delay(16);
}
