#include <iostream>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>

using namespace sf;
using namespace std;

int screen_x = 1136;
int screen_y = 896;

void player_gravity(float& player_y, float& velocityY, bool& onGround, const float& gravity, const float& terminal_Velocity, const int& PlayerHeight, const float& groundLevel)
{
	if (!onGround)
	{
		velocityY += gravity;
		if (velocityY >= terminal_Velocity)
			velocityY = terminal_Velocity;
	}
	else
	{
		velocityY = 0;
	}

	player_y += velocityY;

	if (player_y + PlayerHeight >= groundLevel)
	{
		player_y = groundLevel - PlayerHeight;
		onGround = true;
		velocityY = 0;
	}
	else
	{
		onGround = false;
	}
}

int main()
{
	RenderWindow window(VideoMode({(unsigned)screen_x, (unsigned)screen_y}), "Cuphead");
	window.setVerticalSyncEnabled(true);
	window.setFramerateLimit(60);

	Music gameMusic;
	if (gameMusic.openFromFile("Data/mus.ogg")) {
		gameMusic.setVolume(20);
		gameMusic.play();
		gameMusic.setLooping(true);
	}

	float player_x = 500;
	float player_y = 150;
	float speed = 5;

	const float jumpStrength = -20;
	const float gravity = 1;
	const float terminal_Velocity = 20;

	float velocityY = 0;
	bool onGround = false;
	bool isJumping = false;

	Texture PlayerTexture;
	int PlayerHeight = 102;
	int PlayerWidth = 96;

	if (!PlayerTexture.loadFromFile("Data/player.png")) {
		Image img({64, 64}, Color::Blue);
		PlayerTexture.loadFromImage(img);
	}
	
	Sprite PlayerSprite(PlayerTexture);
	PlayerSprite.setScale({0.75f, 0.75f});
	PlayerSprite.setPosition({player_x, player_y});

	float groundLevel = screen_y - 100;

	Texture groundTexture;
	if (!groundTexture.loadFromFile("Data/ground.png")) {
		Image img({64, 64}, Color(139, 69, 19));
		groundTexture.loadFromImage(img);
	}

	while (window.isOpen())
	{
		while (const auto event = window.pollEvent())
		{
			if (event->is<Event::Closed>())
				window.close();

			if (const auto* keyPressed = event->getIf<Event::KeyPressed>())
			{
				if (keyPressed->code == Keyboard::Key::Space && onGround)
				{
					velocityY = jumpStrength;
					isJumping = true;
					onGround = false;
				}
			}
		}

		if (Keyboard::isKeyPressed(Keyboard::Key::Escape))
			window.close();

		if (Keyboard::isKeyPressed(Keyboard::Key::Left) || Keyboard::isKeyPressed(Keyboard::Key::A))
			player_x -= speed;
		
		if (Keyboard::isKeyPressed(Keyboard::Key::Right) || Keyboard::isKeyPressed(Keyboard::Key::D))
			player_x += speed;

		player_gravity(player_y, velocityY, onGround, gravity, terminal_Velocity, PlayerHeight, groundLevel);

		PlayerSprite.setPosition({player_x, player_y});

		window.clear(Color(135, 206, 235));

		Sprite groundSprite(groundTexture);
		groundSprite.setPosition({0, groundLevel - 2});
		groundSprite.setScale({(float)screen_x / groundTexture.getSize().x,
			(float)(screen_y - groundLevel) / groundTexture.getSize().y});
		window.draw(groundSprite);

		window.draw(PlayerSprite);
		window.display();
	}

	gameMusic.stop();
	return 0;
}
