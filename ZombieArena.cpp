#include "Player.cpp"
#include "bullet.cpp"
#include "zombie.cpp"
#include "pickup.cpp"
#include <SFML/Graphics.hpp>
#include <iostream>
#include <sstream>
using namespace sf;

int createBackground(VertexArray &rVA, IntRect arena);
Zombie *createHorde(int numZombies, IntRect arena);

int main() {
  int wave = 0;

  // The game will always be in one of four states
  enum class State { PAUSED, LEVELING_UP, GAME_OVER, PLAYING };
  State state = State::GAME_OVER;

  // Get the screen resolution and create a fullscreen window
  Vector2f resolution;
  resolution.x = VideoMode::getDesktopMode().width;
  resolution.y = VideoMode::getDesktopMode().height;
  RenderWindow window(VideoMode(resolution.x, resolution.y), "Zombie Arena",
                      Style::Fullscreen);

  // Create an SFML View for the main action
  View mainView(sf::FloatRect(0, 0, resolution.x, resolution.y));
  window.setView(mainView);

  // Prepare for a horde of zombies
  int numZombies;
  int numZombiesAlive;
  Zombie *zombies = nullptr;

  // 100 bullets should do
  Bullet bullets[100];
  int currentBullet = 0;
  int bulletsSpare = 24;
  int bulletsInClip = 6;
  int clipSize = 6;
  float fireRate = 1;

  // When was the fire button last pressed?
  Time lastPressed;

  // Here is our clock for timing everything
  Clock clock;
  // How long has the PLAYING state been active
  Time gameTimeTotal;

  // Where is the mouse in relation to world coordinates
  Vector2f mouseWorldPosition;
  // Where is the mouse in relation to screen coordinates
  Vector2i mouseScreenPosition;

  // Hide the mouse pointer and replace it with crosshair
  window.setMouseCursorVisible(false);
  Texture textureCrosshair;
  textureCrosshair.loadFromFile("graphics/crosshair.png");
  Sprite spriteCrosshair;
  spriteCrosshair.setTexture(textureCrosshair);
  spriteCrosshair.setOrigin(25, 25);

  // Create an instance of the Player class
  Player player;

  // The boundaries of the arena
  IntRect arena;

  // Create the background
  VertexArray background;
  // Load the texture for our background vertex array
  Texture textureBackground;
  textureBackground.loadFromFile("graphics/background_sheet.png");

  // About the game
  int score = 0;
  int hiScore = 0;

  // Create pickups
  Pickup healthPickup(1);
  Pickup ammoPickup(2);

  // For the home/game over screen
  Sprite spriteGameOver;
  Texture textureGameOver;
  textureGameOver.loadFromFile("graphics/background.png");
  spriteGameOver.setTexture(textureGameOver);
  spriteGameOver.setPosition(0, 0);
  // Scale the background to fit the full screen
  spriteGameOver.setScale(
      resolution.x / spriteGameOver.getLocalBounds().width,
      resolution.y / spriteGameOver.getLocalBounds().height);

  // Create a view for the HUD
  View hudView(sf::FloatRect(0, 0, resolution.x, resolution.y));

  // Create a sprite for the ammo icon
  Sprite spriteAmmoIcon;
  Texture textureAmmoIcon;
  textureAmmoIcon.loadFromFile("graphics/ammo_icon.png");
  spriteAmmoIcon.setTexture(textureAmmoIcon);
  spriteAmmoIcon.setPosition(20, resolution.y - 100);

  // Load the font
  Font font;
  font.loadFromFile("fonts/zombiecontrol.ttf");

  // Paused text
  Text pausedText;
  pausedText.setFont(font);
  pausedText.setCharacterSize(155);
  pausedText.setFillColor(Color::White);
  pausedText.setPosition(resolution.x / 2 - 400, resolution.y / 2 - 150);
  pausedText.setString("Press Enter \nto continue");

  // Game Over text
  Text gameOverText;
  gameOverText.setFont(font);
  gameOverText.setCharacterSize(125);
  gameOverText.setFillColor(Color::White);
  gameOverText.setPosition(resolution.x / 2 - 400, resolution.y / 2 + 200);
  gameOverText.setString("Press Enter to play");

  // Level Up text
  Text levelUpText;
  levelUpText.setFont(font);
  levelUpText.setCharacterSize(80);
  levelUpText.setFillColor(Color::White);
  levelUpText.setPosition(150, resolution.y / 4);
  std::stringstream levelUpStream;
  levelUpStream << "1 - Increased rate of fire"
                << "\n2 - Increased clip size (next reload)"
                << "\n3 - Increased max health"
                << "\n4 - Increased run speed"
                << "\n5 - More and better health pickups"
                << "\n6 - More and better ammo pickups";
  levelUpText.setString(levelUpStream.str());

  // Ammo text
  Text ammoText;
  ammoText.setFont(font);
  ammoText.setCharacterSize(55);
  ammoText.setFillColor(Color::White);
  ammoText.setPosition(200, resolution.y - 100);

  // Score text
  Text scoreText;
  scoreText.setFont(font);
  scoreText.setCharacterSize(55);
  scoreText.setFillColor(Color::White);
  scoreText.setPosition(20, 0);

  // Hi Score text
  Text hiScoreText;
  hiScoreText.setFont(font);
  hiScoreText.setCharacterSize(55);
  hiScoreText.setFillColor(Color::White);
  hiScoreText.setPosition(resolution.x / 2 - 100, 0);
  std::stringstream s;
  s << "Hi Score:" << hiScore;
  hiScoreText.setString(s.str());

  // Zombies remaining text
  Text zombiesRemainingText;
  zombiesRemainingText.setFont(font);
  zombiesRemainingText.setCharacterSize(55);
  zombiesRemainingText.setFillColor(Color::White);
  zombiesRemainingText.setPosition(resolution.x / 2 + 150, resolution.y - 100);
  zombiesRemainingText.setString("Zombies:0");

  // Wave number text
  Text waveNumberText;
  waveNumberText.setFont(font);
  waveNumberText.setCharacterSize(55);
  waveNumberText.setFillColor(Color::White);
  waveNumberText.setPosition(resolution.x / 2 - 100, resolution.y - 100);
  waveNumberText.setString("Wave:0");

  // Health bar
  RectangleShape healthBar;
  healthBar.setFillColor(Color::Red);
  healthBar.setPosition(450, resolution.y - 100);

  // The main game loop
  while (window.isOpen()) {
    /*
    ************
    HANDLE INPUT
    ************
    */
    Event event;
    while (window.pollEvent(event)) {
      // Handle the window close event
      if (event.type == Event::Closed) {
        window.close();
      }

      if (event.type == Event::KeyPressed) {
        // Pause a game while playing
        if (event.key.code == Keyboard::Return && state == State::PLAYING) {
          state = State::PAUSED;
        }

        // Restart while paused
        else if (event.key.code == Keyboard::Return &&
                 state == State::PAUSED) {
          state = State::PLAYING;
          // Reset the clock so there isn't a frame jump
          clock.restart();
        }

        // Start a new game while in GAME_OVER state
        else if (event.key.code == Keyboard::Return &&
                 state == State::GAME_OVER) {
          state = State::LEVELING_UP;
          wave = 0;
          currentBullet = 0;
          bulletsSpare = 24;
          bulletsInClip = 6;
          clipSize = 6;
          fireRate = 1;
          score = 0;
          player.resetPlayerStats();
        }

        // Handle LEVELING_UP state upgrade selection
        if (state == State::LEVELING_UP) {
          if (event.key.code == Keyboard::Num1) {
            // Increased rate of fire
            fireRate++;
            state = State::PLAYING;
          } else if (event.key.code == Keyboard::Num2) {
            // Increased clip size
            clipSize += clipSize;
            state = State::PLAYING;
          } else if (event.key.code == Keyboard::Num3) {
            // Increased max health
            player.upgradeHealth();
            state = State::PLAYING;
          } else if (event.key.code == Keyboard::Num4) {
            // Increased run speed
            player.upgradeSpeed();
            state = State::PLAYING;
          } else if (event.key.code == Keyboard::Num5) {
            // More and better health pickups
            healthPickup.upgrade();
            state = State::PLAYING;
          } else if (event.key.code == Keyboard::Num6) {
            // More and better ammo pickups
            ammoPickup.upgrade();
            state = State::PLAYING;
          }

          // Prepare the level! This runs once on transition
          if (state == State::PLAYING) {
            wave++;

            // Size the arena based on wave — start large enough to fill screen
            arena.width = 500 * (wave + 2);
            arena.height = 500 * (wave + 2);
            arena.left = 0;
            arena.top = 0;

            // Pass the vertex array by reference to createBackground
            int tileSize = createBackground(background, arena);

            // Spawn the player in the middle of the arena
            player.spawn(arena, resolution, tileSize);

            // Create a horde of zombies
            numZombies = 10 * wave;
            delete[] zombies;
            zombies = createHorde(numZombies, arena);
            numZombiesAlive = numZombies;

            // Setup the pickups
            healthPickup.setArena(arena);
            ammoPickup.setArena(arena);

            // Reset the clock so there isn't a frame jump
            clock.restart();
          }
        } // End LEVELING_UP

        // Handle reloading while playing
        if (state == State::PLAYING) {
          if (event.key.code == Keyboard::R) {
            if (bulletsSpare >= clipSize) {
              // Plenty of bullets. Reload.
              bulletsInClip = clipSize;
              bulletsSpare -= clipSize;
            } else if (bulletsSpare > 0) {
              // Only few bullets left
              bulletsInClip = bulletsSpare;
              bulletsSpare = 0;
            }
          }
        }
      }
    } // End event polling

    // Handle the player quitting
    if (Keyboard::isKeyPressed(Keyboard::Escape)) {
      window.close();
    }

    // Handle controls while playing
    if (state == State::PLAYING) {
      // Handle the pressing and releasing of the WASD keys
      if (Keyboard::isKeyPressed(Keyboard::W)) {
        player.moveUp();
      } else {
        player.stopUp();
      }

      if (Keyboard::isKeyPressed(Keyboard::S)) {
        player.moveDown();
      } else {
        player.stopDown();
      }

      if (Keyboard::isKeyPressed(Keyboard::A)) {
        player.moveLeft();
      } else {
        player.stopLeft();
      }

      if (Keyboard::isKeyPressed(Keyboard::D)) {
        player.moveRight();
      } else {
        player.stopRight();
      }

      // Fire a bullet
      if (sf::Mouse::isButtonPressed(sf::Mouse::Left)) {
        if (gameTimeTotal.asMilliseconds() - lastPressed.asMilliseconds() >
                1000 / fireRate &&
            bulletsInClip > 0) {
          bullets[currentBullet].shoot(player.getCenter().x,
                                       player.getCenter().y,
                                       mouseWorldPosition.x,
                                       mouseWorldPosition.y);
          currentBullet++;
          if (currentBullet > 99) {
            currentBullet = 0;
          }
          lastPressed = gameTimeTotal;
          bulletsInClip--;
        }
      }
    } // End WASD while playing

    /*
    ****************
    UPDATE THE FRAME
    ****************
    */
    if (state == State::PLAYING) {
      // Update the delta time
      Time dt = clock.restart();
      // Update the total game time
      gameTimeTotal += dt;
      // Make a decimal fraction of 1 from the delta time
      float dtAsSeconds = dt.asSeconds();

      // Where is the mouse pointer
      mouseScreenPosition = Mouse::getPosition(window);

      // Convert mouse position to world coordinates of mainView
      mouseWorldPosition =
          window.mapPixelToCoords(mouseScreenPosition, mainView);
      spriteCrosshair.setPosition(mouseWorldPosition);

      // Update the player
      player.update(dtAsSeconds, mouseScreenPosition);

      // Make a note of the player's new position
      Vector2f playerPosition(player.getCenter());

      // Make the view centre around the player
      mainView.setCenter(player.getCenter());

      // Update zombies
      for (int i = 0; i < numZombies; i++) {
        if (zombies[i].isAlive()) {
          zombies[i].update(dtAsSeconds, playerPosition);
        }
      }

      // Update any bullets that are in-flight
      for (int i = 0; i < 100; i++) {
        if (bullets[i].isInFlight()) {
          bullets[i].update(dtAsSeconds);
        }
      }

      // Pickup updates
      healthPickup.update(dtAsSeconds);
      ammoPickup.update(dtAsSeconds);

      // Collision detection — bullets and zombies
      for (int i = 0; i < 100; i++) {
        for (int j = 0; j < numZombies; j++) {
          if (bullets[i].isInFlight() && zombies[j].isAlive()) {
            if (bullets[i]
                    .getPosition()
                    .intersects(zombies[j].getPosition())) {
              // Stop the bullet
              bullets[i].stop();
              // Register the hit and see if it was a kill
              if (zombies[j].hit()) {
                score += 10;
                if (score >= hiScore) {
                  hiScore = score;
                }
                numZombiesAlive--;
              }
            }
          }
        }
      }

      // Have any zombies touched the player?
      for (int i = 0; i < numZombies; i++) {
        if (player.getPosition().intersects(zombies[i].getPosition()) &&
            zombies[i].isAlive()) {
          player.hit(gameTimeTotal);
          if (player.getHealth() <= 0) {
            state = State::GAME_OVER;
          }
        }
      }

      // Has the player touched a health pickup?
      if (player.getPosition().intersects(healthPickup.getPosition()) &&
          healthPickup.isSpawned()) {
        player.increaseHealthLevel(healthPickup.gotIt());
      }

      // Has the player touched an ammo pickup?
      if (player.getPosition().intersects(ammoPickup.getPosition()) &&
          ammoPickup.isSpawned()) {
        bulletsSpare += ammoPickup.gotIt();
      }

      // Size up the health bar
      healthBar.setSize(Vector2f(player.getHealth() * 3, 70));

      // Update HUD text every frame
      std::stringstream ssAmmo;
      std::stringstream ssScore;
      std::stringstream ssHiScore;
      std::stringstream ssWave;
      std::stringstream ssZombiesAlive;

      ssAmmo << bulletsInClip << "/" << bulletsSpare;
      ammoText.setString(ssAmmo.str());

      ssScore << "Score:" << score;
      scoreText.setString(ssScore.str());

      ssHiScore << "Hi Score:" << hiScore;
      hiScoreText.setString(ssHiScore.str());

      ssWave << "Wave:" << wave;
      waveNumberText.setString(ssWave.str());

      ssZombiesAlive << "Zombies:" << numZombiesAlive;
      zombiesRemainingText.setString(ssZombiesAlive.str());

      // Have all the zombies been killed?
      if (numZombiesAlive == 0) {
        state = State::LEVELING_UP;
      }

    } // End updating the scene

    /*
    **************
    DRAW THE SCENE
    **************
    */
    window.clear();

    if (state == State::PLAYING) {
      // Set the mainView to be displayed in the window
      window.setView(mainView);

      // Draw the background
      window.draw(background, &textureBackground);

      // Draw the bullets
      for (int i = 0; i < 100; i++) {
        if (bullets[i].isInFlight()) {
          window.draw(bullets[i].getShape());
        }
      }

      // Draw the player
      window.draw(player.getSprite());

      // Draw the zombies
      for (int i = 0; i < numZombies; i++) {
        window.draw(zombies[i].getSprite());
      }

      // Draw the pickups if spawned
      if (healthPickup.isSpawned()) {
        window.draw(healthPickup.getSprite());
      }
      if (ammoPickup.isSpawned()) {
        window.draw(ammoPickup.getSprite());
      }

      // Draw the crosshair
      window.draw(spriteCrosshair);

      // Switch to the HUD view and draw HUD elements
      window.setView(hudView);
      window.draw(healthBar);
      window.draw(spriteAmmoIcon);
      window.draw(ammoText);
      window.draw(scoreText);
      window.draw(hiScoreText);
      window.draw(waveNumberText);
      window.draw(zombiesRemainingText);
    }

    if (state == State::LEVELING_UP) {
      window.setView(hudView);
      window.draw(spriteGameOver);
      window.draw(levelUpText);
    }

    if (state == State::PAUSED) {
      // Draw the game world behind the pause overlay
      window.setView(mainView);
      window.draw(background, &textureBackground);
      for (int i = 0; i < 100; i++) {
        if (bullets[i].isInFlight()) {
          window.draw(bullets[i].getShape());
        }
      }
      window.draw(player.getSprite());
      for (int i = 0; i < numZombies; i++) {
        window.draw(zombies[i].getSprite());
      }
      window.draw(spriteCrosshair);

      // Draw pause text on top
      window.setView(hudView);
      window.draw(pausedText);
    }

    if (state == State::GAME_OVER) {
      window.setView(hudView);
      window.draw(spriteGameOver);
      window.draw(gameOverText);
      window.draw(scoreText);
      window.draw(hiScoreText);
    }

    window.display();

  } // End game loop

  // Clean up
  delete[] zombies;
  return 0;
}

int createBackground(VertexArray &rVA, IntRect arena) {
  const int TILE_SIZE = 50;
  const int TILE_TYPES = 3;
  const int VERTS_IN_QUAD = 4;

  int worldWidth = arena.width / TILE_SIZE;
  int worldHeight = arena.height / TILE_SIZE;

  rVA.setPrimitiveType(Quads);
  rVA.resize(worldWidth * worldHeight * VERTS_IN_QUAD);

  int currentVertex = 0;
  for (int w = 0; w < worldWidth; w++) {
    for (int h = 0; h < worldHeight; h++) {
      rVA[currentVertex + 0].position = Vector2f(w * TILE_SIZE, h * TILE_SIZE);
      rVA[currentVertex + 1].position =
          Vector2f((w * TILE_SIZE) + TILE_SIZE, h * TILE_SIZE);
      rVA[currentVertex + 2].position =
          Vector2f((w * TILE_SIZE) + TILE_SIZE, (h * TILE_SIZE) + TILE_SIZE);
      rVA[currentVertex + 3].position =
          Vector2f((w * TILE_SIZE), (h * TILE_SIZE) + TILE_SIZE);

      if (h == 0 || h == worldHeight - 1 || w == 0 || w == worldWidth - 1) {
        // Wall texture
        rVA[currentVertex + 0].texCoords =
            Vector2f(0, 0 + TILE_TYPES * TILE_SIZE);
        rVA[currentVertex + 1].texCoords =
            Vector2f(TILE_SIZE, 0 + TILE_TYPES * TILE_SIZE);
        rVA[currentVertex + 2].texCoords =
            Vector2f(TILE_SIZE, TILE_SIZE + TILE_TYPES * TILE_SIZE);
        rVA[currentVertex + 3].texCoords =
            Vector2f(0, TILE_SIZE + TILE_TYPES * TILE_SIZE);
      } else {
        // Random floor texture
        srand((int)time(0) + h * w - h);
        int mOrG = (rand() % TILE_TYPES);
        int verticalOffset = mOrG * TILE_SIZE;

        rVA[currentVertex + 0].texCoords = Vector2f(0, 0 + verticalOffset);
        rVA[currentVertex + 1].texCoords =
            Vector2f(TILE_SIZE, 0 + verticalOffset);
        rVA[currentVertex + 2].texCoords =
            Vector2f(TILE_SIZE, TILE_SIZE + verticalOffset);
        rVA[currentVertex + 3].texCoords =
            Vector2f(0, TILE_SIZE + verticalOffset);
      }

      currentVertex = currentVertex + VERTS_IN_QUAD;
    }
  }
  return TILE_SIZE;
}

Zombie *createHorde(int numZombies, IntRect arena) {
  Zombie *zombies = new Zombie[numZombies];
  int maxX = arena.width - 20;
  int minX = arena.left + 20;
  int maxY = arena.height - 20;
  int minY = arena.top + 20;

  for (int i = 0; i < numZombies; i++) {
    srand((int)time(0) * i);
    int side = (rand() % 4);
    float x, y;
    switch (side) {
    case 0:
      x = minX;
      y = (rand() % maxY) + minY;
      break;
    case 1:
      x = maxX;
      y = (rand() % maxY) + minY;
      break;
    case 2:
      y = minY;
      x = (rand() % maxX) + minX;
      break;
    case 3:
      y = maxY;
      x = (rand() % maxX) + minX;
      break;
    }
    srand((int)time(0) * i * 2);
    int type = (rand() % 3);
    zombies[i].spawn(x, y, type, i);
  }
  return zombies;
}