#pragma once
#include "helper.h"
#include "raylib.h"
#include <stdexcept>
#include <string>
#include <vector>

using Animation = std::vector<Texture2D>;

struct ZombieArt {
    Animation walk;
    Animation attack;
};

class Graphics {
    std::vector<Texture2D> textures;

    // These frames have a white matte. Keep white details inside the outlines.
    static void clearNewspaperMatte(Image& image) {
        ImageFormat(&image, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
        auto* pixels = static_cast<Color*>(image.data);
        std::vector<int> pending{0};
        while (!pending.empty()) {
            const int i = pending.back();
            pending.pop_back();
            Color& pixel = pixels[i];
            if (!pixel.a || pixel.r < 245 || pixel.g < 245 || pixel.b < 245) continue;
            pixel.a = 0;
            if (i % image.width > 0) pending.push_back(i - 1);
            if (i % image.width < image.width - 1) pending.push_back(i + 1);
            if (i >= image.width) pending.push_back(i - image.width);
            if (i + image.width < image.width * image.height) pending.push_back(i + image.width);
        }
    }

    Texture2D load(const std::string& file) {
        const std::string path = std::string(GetApplicationDirectory()) + "graphics/" + file + ".png";
        Image image = LoadImage(path.c_str());
        if (!IsImageValid(image)) throw std::runtime_error("Cannot read " + path);
        if (file.find("Zombies/NewspaperZombie/") == 0) clearNewspaperMatte(image);
        Texture2D texture = LoadTextureFromImage(image);
        UnloadImage(image);
        if (!IsTextureValid(texture)) throw std::runtime_error("Cannot load " + path);
        textures.push_back(texture);
        SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
        return texture;
    }

    Animation sequence(const std::string& folder, int count) {
        const std::string prefix = folder + "/" + folder.substr(folder.rfind('/') + 1) + "_";
        Animation frames;
        for (int i = 0; i < count; ++i) {
            frames.push_back(load(prefix + std::to_string(i)));
        }
        return frames;
    }

    ZombieArt zombieArt(const std::string& folder, int walk, int attack) {
        return {sequence("Zombies/" + folder, walk), sequence("Zombies/" + folder + "Attack", attack)};
    }

public:
    Graphics() = default;
    Graphics(const Graphics&) = delete;
    Graphics& operator=(const Graphics&) = delete;
    ~Graphics() {
        for (Texture2D texture : textures) UnloadTexture(texture);
    }

    Texture2D menu, start, lawn, mower, pea, icePea, buriedMine;
    Texture2D cards[PLANT_CHERRY_BOMB + 1]{};
    Animation plants[PLANT_CHERRY_BOMB + 1];
    Animation cracked, broken, sun;
    ZombieArt regular, flag, cone, bucket, newspaper, angry;

    void loadAll() {
        menu = load("Screen/MainMenu");
        start = load("Screen/StartButton");
        lawn = load("Items/Background/Background_0");
        mower = load("Screen/car");
        pea = load("Bullets/PeaNormal/PeaNormal_0");
        icePea = load("Bullets/PeaIce/PeaIce_0");
        buriedMine = load("Plants/PotatoMine/PotatoMineInit/PotatoMineInit_0");
        sun = sequence("Plants/Sun", 23);
        cracked = sequence("Plants/WallNut/WallNut_cracked1", 11);
        broken = sequence("Plants/WallNut/WallNut_cracked2", 15);

        auto plant = [&](PlantType type, const char* card, const char* folder, int count) {
            cards[type] = load(std::string("Cards/card_") + card);
            plants[type] = sequence(std::string("Plants/") + folder, count);
        };
        plant(PLANT_SUNFLOWER, "sunflower", "SunFlower", 18);
        plant(PLANT_PEASHOOTER, "peashooter", "Peashooter", 13);
        plant(PLANT_WALLNUT, "wallnut", "WallNut/WallNut", 16);
        plant(PLANT_SNOW_PEA, "snowpea", "SnowPea", 15);
        plant(PLANT_REPEATER, "repeaterpea", "RepeaterPea", 15);
        plant(PLANT_POTATO_MINE, "potatomine", "PotatoMine/PotatoMine", 8);
        plant(PLANT_CHERRY_BOMB, "cherrybomb", "CherryBomb", 8);

        regular = zombieArt("NormalZombie/Zombie", 22, 21);
        flag = zombieArt("FlagZombie/FlagZombie", 12, 11);
        cone = zombieArt("ConeheadZombie/ConeheadZombie", 21, 11);
        bucket = zombieArt("BucketheadZombie/BucketheadZombie", 15, 11);
        newspaper = zombieArt("NewspaperZombie/NewspaperZombie", 19, 8);
        angry = zombieArt("NewspaperZombie/NewspaperZombieNoPaper", 14, 7);
    }

    const ZombieArt& zombie(const Zombie& z) const {
        switch (z.type) {
            case ZOMBIE_SMART_SWITCHER: return flag;
            case ZOMBIE_CONEHEAD: return cone;
            case ZOMBIE_BUCKETHEAD: return bucket;
            case ZOMBIE_NEWSPAPER: return z.hp < 80 ? angry : newspaper;
            default: return regular;
        }
    }
};
