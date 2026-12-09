#include <gamma.h>
#include <RGBmatrixPanel.h>
#include <Adafruit_GFX.h>

// define the wiring of the LED screen
const uint8_t CLK  = 8;
const uint8_t LAT = A3;
const uint8_t OE = 9;
const uint8_t A = A0;
const uint8_t B = A1;
const uint8_t C = A2;

// define the wiring of the inputs
const int POTENTIOMETER_PIN_NUMBER = 5;
const int BUTTON_PIN_NUMBER = 10;

// global constant for the number of Invaders in the game
const int NUM_ENEMIES = 14;
const int ROW_SIZE = 7;
const int BALL_TICK = 50;
const int POWERUP_TICK = 1000;

// a global variable that represents the LED screen
RGBmatrixPanel matrix(A, B, C, CLK, LAT, OE, false);

// the following functions are for printing messages
void print_level(int level);
void print_lives(int lives);
void game_over();

class Color {
  public:
    int red;
    int green;
    int blue;
    Color() {
      red = 0;
      green = 0;
      blue = 0;
    }
    Color(int r, int g, int b) {
      red = r;
      green = g;
      blue = b;
    }
    uint16_t to_333() const {
      return matrix.Color333(red, green, blue);
    }
};

const Color BLACK(0, 0, 0);
const Color RED(4, 0, 0);
const Color ORANGE(6, 1, 0);
const Color YELLOW(4, 4, 0);
const Color GREEN(0, 4, 0);
const Color BLUE(0, 0, 4);
const Color PURPLE(1, 0, 2);
const Color WHITE(4, 4, 4);
const Color LIME(2, 4, 0);
const Color AQUA(0, 4, 4);

class Invader {
  public:
    // Constructors
    Invader() {
      x = 0;
      y = 0;
      strength = 0;
      move_left = true;
    }
    // sets values for private date members x and y
    Invader(int x_arg, int y_arg) {
      x = x_arg;
      y = y_arg;
      move_left = true;
    }
    // sets values for private data members
    Invader(int x_arg, int y_arg, int strength_arg) {
      x = x_arg;
      y = y_arg;
      strength = strength_arg;
      move_left = true;
    }
    // sets values for private data members
    void initialize(int x_arg, int y_arg, int strength_arg) {
      x = x_arg;
      y = y_arg;
      strength = strength_arg;
      move_left = true;
    }
    
    // getters
    int get_x() const {
      return x;
    }
    int get_y() const {
      return y;
    }
    int get_strength() const {
      return strength;
    }
    void set_strength(int input) {
      strength = input;
    }

    // Moves the Invader down the screen by one row
    // Modifies: y
    void move() {
      y++;      
      if (move_left) {
        x -= 2;
        move_left = false;
      } else {
        x += 2;
        move_left = true;
      }
    }
    
    // draws the Invader if its strength is greater than 0
    // calls: draw_with_rgb
    void draw() {
      if (strength == 1){
        draw_with_rgb(RED, BLUE);
      }
      else if (strength == 2){
        draw_with_rgb(ORANGE, BLUE);
      }
      else if (strength == 3){
        draw_with_rgb(YELLOW, BLUE);
      }
      else if (strength == 4){
        draw_with_rgb(GREEN, BLUE);
      }
      else if (strength == 5){
        draw_with_rgb(BLUE, BLUE);
      }
      else if (strength == 6){
        draw_with_rgb(PURPLE, BLUE);
      }
      else if (strength == 7){
        draw_with_rgb(WHITE, BLUE);
      }
    }
    
    // draws black where the Invader used to be
    // calls: draw_with_rgb
    void erase() {
      draw_with_rgb(BLACK, BLACK);
    }    
    
    // Invader is hit by a Cannonball.
    // Modifies: strength
    // calls: draw, erase
    void hit(int damage) {
      strength -= damage;
      if(strength > 0){
        draw();
      } else {
        erase();
      }
    }

  private:
    int x;
    int y;
    int strength;
    bool move_left;
    
    // draws the Invader
    void draw_with_rgb(Color body_color, Color eye_color) {
      int start_x = get_x();
      int start_y = get_y();
      matrix.drawPixel(start_x, start_y, BLACK.to_333());
      matrix.drawPixel(start_x+1, start_y, body_color.to_333());
      matrix.drawPixel(start_x+2, start_y, body_color.to_333());
      matrix.drawPixel(start_x+3, start_y, BLACK.to_333());
      matrix.drawPixel(start_x, start_y+1,  body_color.to_333());
      matrix.drawPixel(start_x+1, start_y+1, eye_color.to_333());
      matrix.drawPixel(start_x+2, start_y+1, eye_color.to_333());
      matrix.drawPixel(start_x+3, start_y+1, body_color.to_333());
      matrix.drawPixel(start_x, start_y+2,  body_color.to_333());
      matrix.drawPixel(start_x+1, start_y+2, body_color.to_333());
      matrix.drawPixel(start_x+2, start_y+2, body_color.to_333());
      matrix.drawPixel(start_x+3, start_y+2, body_color.to_333());
      matrix.drawPixel(start_x, start_y+3,  body_color.to_333());
      matrix.drawPixel(start_x+3, start_y+3, body_color.to_333());
    }
};

class Cannonball {
  public:
    // Ball starts at (0, 0) and is not flying
    Cannonball() {
      x = 0;
      y = 0;
      fired = false;
      damage = 1;
    }
    
    // resets private data members to initial values
    // Puts ball back to how it started (not flying, 0,0)
    // Does not reset damage so powerup doesn't end after 1 shot
    void reset() {
      erase();
      x = 0;
      y = 0;
      fired = false;
    }
    
    // getters
    // Returns ball's column (left/ right position)
    int get_x() const {
      return x;
    }
    // Returns ball's row (up/down position)
    int get_y() const {
      return y;
    }
    // Returns true if ball is currently flying
    // Denies second ball mid shot
    bool has_been_fired() const {
      return fired;
    }


    // how much strength one hit takes off invader
    int get_damage() const {
      return damage;
    }

    // Game call set damage(2) when power up starts, (1) when its done
    void set_damage(int damage_arg) {
      damage = damage_arg;
    }
    
    // sets private data members
    // Launches ball from a starting spot
    // Game calls this when button pressed, passing in spot
    // above cannon's barrel
    void fire(int x_arg, int y_arg) {
    if (!fired) {
      x = x_arg;
      y = y_arg;
      fired = true;
      }
    }
    
    // moves the Cannonball and detects if it goes off the screen
    // Modifies: y, fired
    // Moves ball up one row each time called
    // Checks if ball flew off top of screen
    void move() {
      if (!fired) {
        return;
      }

      y = y - 1;

      int bottomLED = y + 1; // ball is 2 LED tall this is lower one
      if (bottomLED < 0) {
        fired = false;
      }
    }
    
    // resets private data members to initial values
    // Called when ball hits invader
    // Ball is gone, so reset it
    void hit() {
      reset();
    }
    
    // draws the Cannonball, if it is fired
    // Lights up ball on screen
    // orange normal, white power up
    void draw() {
      if (fired) {
        Color shotColor = ORANGE;
        if (damage > 1) {
          shotColor = WHITE;
        }
        matrix.drawPixel(x, y, shotColor.to_333());
        matrix.drawPixel(x, y + 1, shotColor.to_333());
      }
    }
    
    // draws black where the Cannonball used to be
    // Turns off ball's LED
    // Must be called before move(), or ball will leave
    // orange trail
    void erase() {
      matrix.drawPixel(x, y, BLACK.to_333());
      matrix.drawPixel(x, y + 1, BLACK.to_333());
    }

  private:
    int x;
    int y;
    bool fired;
    int damage;
};

class Player {
  public:
    Player() {
      x = 0;
      y = 13;
      lives = 3;
      color = AQUA;
    }
    
    // getters
    int get_x() const {
      return x;
    }
    int get_y() const {
      return y;
    }
    int get_lives() const {
      return lives;
    }
    
    // setter
    void set_x(int x_arg) {
      if(x_arg < 0) {
        x = 0;
      }
      else if (x_arg > 31) {
        x = 31;
      }
      else {
        x = x_arg;
      }
    }

    void set_color(Color input) {
      color = input;
      return;
    }

    void set_lives(int lives_arg) {
        if (lives_arg >= 0) {
          lives = lives_arg;
        }
    
    }
    
    // Modifies: lives
    void die() {
      lives--;
      if (lives < 1) {
        game_over();
      }
    }
    
    // draws the Player
    // calls: draw_with_rgb
    void draw() {
      draw_with_rgb(color);
    }
    
    // draws black where the Player used to be
    // calls: draw_with_rgb
    void erase() {
      draw_with_rgb(BLACK);
    }

    void one_up() {
      if (lives < 10) {
        lives++;
      }
      color = GREEN;
    }

  private:
    // The x,y coordinate is the top center piece of the player
    int x;
    int y;
    int lives;
    Color color;

    // sets private data members x and y to initial values
    void initialize(int x_arg, int y_arg) {
      x = x_arg;
      y = y_arg;
    }
    
    // draws the player
    void draw_with_rgb(Color color) {
      matrix.drawPixel(x, y, color.to_333());
      matrix.drawPixel(x, y+1, color.to_333());
      matrix.drawPixel(x-1,y+1, color.to_333());
      matrix.drawPixel(x+1,y+1, color.to_333());

    }
};

class Powerup {
  public:
    // Constructor
   Powerup() {
      type = random(0,3);
      duration = 0;
   }
    void tick() {
      // decrements duration
      if (duration > 0) {
        duration -= 1000;
      }
      return;
    }

    void set_type(int input) {
      type = input;
      return;
    }


    void set_duration(int input) {
      duration = input;
      return;
    }

    int get_type() {
      return type;
    }

    int get_duration() {
      return duration;
    }

    void on_one_up(Player &player) {
      if (type == 0) {
        player.one_up();
      }
    }

    void on_strong_ball(Cannonball &ball) {
      if (type == 1) {
        ball.set_damage(2);
      }
    }

  private:
    int type;
    int duration;
};

class Game {
  public:
    Game() {
      level = 0;
      drop_chance = 10;
      powerup_active = false;
    }

    void weaken() {
      // Save old strength values
      for (int i = 0; i < NUM_ENEMIES; i++) {
        old_strength[i] = enemies[i].get_strength();
      }
      // Set all invaders to 1 strength
      for (int i = 0; i < NUM_ENEMIES; i++){
        if(enemies[i].get_strength() > 0){
          enemies[i].set_strength(1);
        }
      }
    }

    void restore() {
      ball.set_damage(1);
      player.set_color(AQUA);
      powerup_active = false;
      if (powerup.get_type() == 2) {
        for (int i = 0; i < NUM_ENEMIES; i++) {
          if (enemies[i].get_strength() > 0) {
            enemies[i].set_strength(old_strength[i]);
          }
        }
      }
    }
    
    // sets up a new game of Space Invaders
    // Modifies: global variable matrix

    void setup_game() {
      choose_difficulty();
      level = 0;
      player.set_lives(3);
    }
    
    // advances the game simulation one step and renders the graphics
    // see spec for details of game
    // Modifies: global variable matrix
    void update(int potentiometer_value, bool button_pressed) {

      // Update player position
      int player_x = map(potentiometer_value, 0, 1023, 0, 31);

      if (player_x != player.get_x()) {
        player.erase();
        player.set_x(player_x);
      }

      // Powerup tick
      if (millis() - powerup_time >= POWERUP_TICK) {
        powerup.tick();
        powerup_time = millis();
        if (powerup_active && powerup.get_duration() <= 0) {
          restore();
        }
      }

      // Draw HUD
      for (int i = 0; i < player.get_lives(); i++) {
        matrix.drawPixel(31 - i, 15, GREEN.to_333());
      }
      if (powerup.get_type() == 1) {
        timer_color = WHITE;
      } else if (powerup.get_type() == 2) {
        timer_color = RED;
      } else if (powerup.get_type() == 0) {
        timer_color = BLACK;
      }
      for (int i = 0; i < 5; i++) {
        matrix.drawPixel(i, 15, BLACK.to_333());
      }
      for (int i = 0; i < powerup.get_duration() / 1000; i++) {
        matrix.drawPixel(i, 15, timer_color.to_333());
      }

      // Fire cannonball
      if (!ball.has_been_fired() && button_pressed) {
        ball.fire(player_x, 12);
        ball_time = millis();
      }

      // Cannonball tick
      if (ball.has_been_fired() && millis() - ball_time >= BALL_TICK) {

          ball.erase();
          ball.move();

          ball_time = millis();
      }

      // Check invader collisions
      for (int i = 0; i < NUM_ENEMIES; i++) {

        if (enemies[i].get_strength() > 0) {

          int enemy_y = enemies[i].get_y();
          int enemy_x = enemies[i].get_x();

          // Check for invader reaches bottom row
          if (enemy_y >= 11) {
            level--;
            player.die();
            reset_level();
            return;
          }
          
          // Check for invader-player collision
          if (enemy_y >= 10 && (enemy_x == player_x || enemy_x + 3 == player_x)) {
            level--;
            player.die();
            reset_level();
            return;
          }
          
          // Check for invader-ball collision
          if (ball.has_been_fired()) {
            int x_difference = ball.get_x() - enemy_x;
          
            if ((x_difference == 0 || x_difference == 3) && ball.get_y() <= enemy_y + 3) {

              enemies[i].hit(ball.get_damage());
              ball.hit();
              
              if (enemies[i].get_strength() <= 0) {
                if (!powerup_active && random(0,100) < drop_chance) {
                  // Power up drops
                  powerup_active = true;
                  powerup_time = millis();
                  powerup.set_type(random(0,3));
                  if (powerup.get_type() == 0) {
                    // one up
                    powerup.on_one_up(player);
                    player.set_color(GREEN);
                    powerup.set_duration(1000);
                  } else if (powerup.get_type() == 1) {
                    // strength
                    powerup.on_strong_ball(ball);
                    powerup.set_duration(5000);
                  } else if (powerup.get_type() == 2) {
                    // weaken
                    weaken();
                    powerup.set_duration(5000);
                  }
                }
              }

            } else if ((x_difference == 1 || x_difference == 2) && ball.get_y() <= enemy_y + 2) {

              enemies[i].hit(ball.get_damage());
              ball.hit();

              if (enemies[i].get_strength() <= 0) {
                if (!powerup_active && random(0,100) < drop_chance) {
                  // Power up drops
                  powerup_active = true;
                  powerup_time = millis();
                  powerup.set_type(random(0,3));
                  if (powerup.get_type() == 0) {
                    // one up
                    powerup.on_one_up(player);
                    powerup.set_duration(1000);
                    player.set_color(GREEN);
                  } else if (powerup.get_type() == 1) {
                    // strength
                    powerup.on_strong_ball(ball);
                    powerup.set_duration(5000);
                  } else if (powerup.get_type() == 2) {
                    // weaken
                    weaken();
                    powerup.set_duration(5000);
                  }
                }
              }
            }
          }
        }
      }
      
      // Invader tick
      if (millis() - enemy_time >= invader_tick) {

        bool bottom_row_alive = false;
        // Check if bottom row is alive
        for (int i = ROW_SIZE; i < NUM_ENEMIES; i++) {
          if (enemies[i].get_strength() > 0) {
            bottom_row_alive = true;
            break;
          }
        }

        // Move bottom row of invaders
        for (int i = 0; i < NUM_ENEMIES; i++) {

          if (bottom_row_alive && i >= ROW_SIZE) {

            if (enemies[i].get_strength() > 0) {
              enemies[i].erase();
              enemies[i].move();
            }

          } else if (!bottom_row_alive && i < ROW_SIZE) {

            if (enemies[i].get_strength() > 0) {
            enemies[i].erase();
            enemies[i].move();
            }
          }
        }

        enemy_time = millis();
      }

      // Check if level cleared
      if (level_cleared()) {
        reset_level();
      }
      
      // Draw everything
      for (int i = 0; i < NUM_ENEMIES; i++) {
        enemies[i].draw();
      }
      player.draw();
      ball.draw();
    }

    // set up a level
    void reset_level() {
      level++;
      ball.reset();
      powerup.set_duration(0);
      restore();
      print_level(level);
      print_lives(player.get_lives());

      // Initialize enemies based on level
      for (int i = 0; i < NUM_ENEMIES; i++) {
        // Invaders are 4 wide and 4 tall
        int x = (i % ROW_SIZE) * 4 + 3;
        int y = 0;
        if (i >= ROW_SIZE) {
          y = 4;
        }
        int strength = 0;

        if (level == 1 && i < ROW_SIZE) {
          // Level 1: 8 invaders with strength 1
          strength = 1;

        } else if (level == 2) {
          // Level 2: 16 invaders with strength alternating 1 and 2
          strength = (i % 2) + 1;

        } else if (level == 3) {
          // Level 3: 16 invaders with strength alternating 1 through 5
          strength = (i % 5) + 1;

        } else if (level == 4) {
          // Level 4: 16 invaders with strength alternating 5,4 on top row and 2,3 on bottom row
          if (i < ROW_SIZE) {
            strength = 5 - (i % 2);
          } else {
            strength = (i % 2) + 2;
          }

        } else if (level > 4) {
          // Level 5+: 16 invaders with random strength
          strength = random(1, 8);

        }
        enemies[i].initialize(x, y, strength);
        old_strength[i] = strength;
      }
      enemy_time = millis();
      ball_time = millis();
      powerup_time = millis();
    }

  private:
    int level;
    int old_strength[NUM_ENEMIES];
    int drop_chance;
    int invader_tick;
    bool powerup_active;
    unsigned long enemy_time;
    unsigned long ball_time;
    unsigned long powerup_time;
    Player player;
    Cannonball ball;
    Invader enemies[NUM_ENEMIES];
    Powerup powerup;
    Color timer_color;








    void draw_menu_labels(int choice) {
      matrix.fillScreen(BLACK.to_333());
      matrix.setTextSize(1);
      matrix.setTextColor(WHITE.to_333());
      matrix.setCursor(0, 0);
      matrix.print("Start");

      // curr difficulty on second row.
      matrix.setCursor(0, 8);
        if (choice == 0) {
          matrix.setTextColor(GREEN.to_333());
          matrix.print("Easy");
        } 
        else if (choice == 1) {
          matrix.setTextColor(YELLOW.to_333());
          matrix.print("Med");
        }
        else {
          matrix.setTextColor(RED.to_333());
          matrix.print("Hard");
        }
}

    void choose_difficulty() {
      const int drop_rates[] = {90, 50, 20};
      const int invader_speed[] = {2000, 1750, 1500};
      int previous_choice = -1;
      bool button_ready = false;

      while (true) {
        // Divide the knob range into three choices: 0, 1, or 2.
        int choice = analogRead(POTENTIOMETER_PIN_NUMBER) / 342;

        // Draw the menu the first time and whenever the choice changes.
        if (choice != previous_choice) {
          draw_menu_labels(choice);
          previous_choice = choice;
        }

        // Wait for a fresh press, even if the button was held during reset.
        if (digitalRead(BUTTON_PIN_NUMBER) == LOW) {
          button_ready = true;
        } 
        else if (button_ready) {
          delay(20);
          if (digitalRead(BUTTON_PIN_NUMBER) == HIGH) {
            drop_chance = drop_rates[choice];
            invader_tick = invader_speed[choice];
            break;
          }
        }

        
      }

    }








    // check if player defeated all invaders in current level
    bool level_cleared() {
      for (int i = 0; i < NUM_ENEMIES; i++) {
        if (enemies[i].get_strength() > 0) {
          return false;
        }
      }
      return true;
    }
};

// a global variable that represents the game Space Invaders
Game game;

// see https://www.arduino.cc/reference/en/language/structure/sketch/setup/
void setup() {
  Serial.begin(9600);
  pinMode(BUTTON_PIN_NUMBER, INPUT);
  matrix.begin();
  randomSeed(analogRead(4));
  game.setup_game();
  game.reset_level();
}

// see https://www.arduino.cc/reference/en/language/structure/sketch/loop/
void loop() {
  int potentiometer_value = analogRead(POTENTIOMETER_PIN_NUMBER);
  bool button_pressed = (digitalRead(BUTTON_PIN_NUMBER) == HIGH);
  game.update(potentiometer_value, button_pressed);
}

// displays Level
void print_level(int level) {

  matrix.fillScreen(BLACK.to_333());
  matrix.setTextSize(1);
  matrix.setTextColor(WHITE.to_333());
  matrix.setCursor(0,0);
  matrix.print("Level");

  matrix.setCursor(0,8);
  matrix.print(level);

  delay(2000);
  matrix.fillScreen(BLACK.to_333());
}

// displays number of lives
void print_lives(int lives) {
  matrix.fillScreen(BLACK.to_333());
  matrix.setTextSize(1);
  matrix.setTextColor(WHITE.to_333());
  matrix.setCursor(0,0);
  matrix.print("Lives");

  matrix.setCursor(0,8);
  matrix.print(lives);

  delay(2000);
  matrix.fillScreen(BLACK.to_333());
}

// displays "game over"
void game_over() {
  matrix.fillScreen(BLACK.to_333());
  matrix.setTextSize(1);
  matrix.setTextColor(WHITE.to_333());
  matrix.setCursor(0,0);
  matrix.print("Game over");
  delay(5000);

  game.setup_game();
}
