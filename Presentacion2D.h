#pragma once
// Included by Grafico.cpp after raylib, the game headers and using namespace std.
static const Color bg ={9, 15, 27, 255}, panel ={20, 31, 48, 255}, ink ={238, 244, 249, 255}, muted ={154, 176, 194, 255}, accent ={60, 224, 168, 255};
static const Color edge ={44, 65, 83, 255}, gold ={247, 200, 91, 255};
static Font uiFont{};
static bool customFont = false;
static Sound clickSound{}, goalSound{}, whistleSound{}, crowdSound{};
static bool audio = false, soundOn = true;
static void initFont() {
    uiFont = GetFontDefault();
    const char* paths[] ={"assets/Inter-Regular.ttf", "C:/Windows/Fonts/segoeui.ttf", "C:/Windows/Fonts/arial.ttf"};
    for (const char* p:paths)if (FileExists(p)) {
        Font f = LoadFontEx(p, 64, nullptr, 0);
        if (f.texture.id != 0 && f.texture.id != GetFontDefault().texture.id) {
            uiFont = f;
            customFont = true;
            SetTextureFilter(uiFont.texture, TEXTURE_FILTER_BILINEAR);
            break;
        }
    }

}

static int tw(const string& s, int size = 18) {
    return int(MeasureTextEx(uiFont, s.c_str(), float(size), 1).x);
}

static void txt(const string& s, int x, int y, int size = 20, Color c = ink) {
    DrawTextEx(uiFont, s.c_str(),{float(x), float(y)}, float(size), 1, c);
}

static string cut(string s, int width, int size = 18) {
    if (width <= 0)return "";
    if (tw(s, size) <= width)return s;
    while (!s.empty() && tw(s +"...", size)>width) {
        size_t p = s.size() - 1;
        while (p>0 &&(static_cast<unsigned char>(s[p])&0xc0) == 0x80)--p;
        s.erase(p);
    }

    return tw(s +"...", size) <= width ? s +"...":"";
}

static void centered(const string& s, int cx, int y, int size = 20, Color c = ink) {
    txt(s, cx - tw(s, size) / 2, y, size, c);
}

static void tile(int x, int y, int w, int h, Color color = panel) {
    Rectangle r ={float(x), float(y), float(w), float(h)};
    DrawRectangleRounded({r.x, r.y + 3, r.width, r.height}, .12f, 8,{0, 0, 0, 60});
    DrawRectangleRounded(r, .12f, 8, color);
}

static void line(int x1, int y1, int x2, int y2, Color c = edge) {
    DrawLine(x1, y1, x2, y2, c);
}

static Sound tone(float hz, float seconds) {
    vector<short> data(size_t(44100*seconds));
    for (size_t i = 0; i<data.size();++i) {
        float t = float(i) / 44100;
        float env = 1 - t / seconds;
        data[i] = short(7600*(sin(2*PI*hz*t) +.2*sin(2*PI*hz*2*t))*env);
    }

    Wave w ={unsigned(data.size()), 44100, 16, 1, data.data()};
    return LoadSoundFromWave(w);
}

// Procedural ambience: no downloaded recordings or external sound assets.
static Sound stadiumSound(bool goal) {
    const float seconds = goal ? 1.9f:5.f;
    vector<short> data(size_t(44100*seconds));
    mt19937 gen(goal ? 911:310);
    uniform_real_distribution<float> noise(-1, 1);
    float filtered = 0;
    for (size_t i = 0; i<data.size();++i) {
        float t = float(i) / 44100;
        filtered = .965f*filtered +.035f*noise(gen);
        float ambience = filtered*.8f+noise(gen)*.035f+sin(2*PI*106*t)*.018f+sin(2*PI*153*t)*.012f;
        float env = goal ? max(0.f, 1 - t / seconds):(.7f+.2f*sin(2*PI*t / seconds));
        float chime = goal ?(.035f*sin(2*PI*523*t) +.035f*sin(2*PI*659*t) +.035f*sin(2*PI*784*t))*env:0;
        data[i] = short(clamp((ambience*env*(goal ? 1.9f:.65f) + chime)*24000.f, -30000.f, 30000.f));
    }

    Wave w ={unsigned(data.size()), 44100, 16, 1, data.data()};
    return LoadSoundFromWave(w);
}

static void play(Sound s) {
    if (audio && soundOn)PlaySound(s);
}

static void ambience(bool enabled) {
    if (!audio)return;
    if (enabled && soundOn) {
        if (!IsSoundPlaying(crowdSound))PlaySound(crowdSound);
    } else if (IsSoundPlaying(crowdSound))StopSound(crowdSound);
}

static bool uiBlocked = false;
static bool button(string s, int x, int y, int w, int h, bool selected = false) {
    Rectangle r ={float(x), float(y), float(w), float(h)};
    bool hover = !uiBlocked && CheckCollisionPointRec(GetMousePosition(), r);
    Color fill = selected ? accent:hover ? Color{42, 66, 83, 255}:Color{25, 40, 57, 255};
    DrawRectangleRounded(r, .23f, 8, fill);
    if (!selected && hover)DrawRectangle(x + 3, y + 8, 3, max(1, h - 16), accent);
    txt(cut(s, w - 23, min(18, h - 6)), x + 12, y +(h - min(18, h - 6)) / 2, min(18, h - 6), selected ? bg:ink);
    if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        play(clickSound);
        return true;
    }

    return false;
}

static unsigned clubHash(const string& s) {
    unsigned h = 2166136261u;
    for (unsigned char c:s) {
        h^=c;
        h *= 16777619u;
    }

    return h;
}

static Color clubColor(const string& s) {
    static const Color colors[] ={ {
        65, 152, 235, 255
    },{212, 64, 80, 255},{93, 185, 133, 255},{168, 115, 222, 255},{218, 146, 60, 255},{50, 178, 190, 255}};
    return colors[clubHash(s) % 6];
}

static string initials(const string& s) {
    string out;
    bool word = true;
    for (unsigned char c:s) {
        if (c == ' ' || c == '-') {
            word = true;
            continue;
        }
        if (word && c<128 && isalnum(c) && out.size()<3)out += char(toupper(c));
        word = false;
    }

    if (out.size()<2 && s.size() >= 2 &&(unsigned char)s[1]<128)out += char(toupper((unsigned char)s[1]));
    return out.empty() ? "FC":out;
}

// Original procedural shield; not an official club logo.
static void crest(const string& s, int x, int y, int size, Color color) {
    float a = float(size);
    Vector2 p ={x + a / 2, y + a*.52f};
    DrawPoly({p.x, p.y + 2}, 6, a*.54f, 0, Color{0, 0, 0, 100});
    DrawPoly(p, 6, a*.51f, 0, color);
    DrawPolyLines(p, 6, a*.51f, 0, ink);
    DrawRectangle(x + int(a*.19f), y + int(a*.33f), int(a*.62f), int(a*.29f),{8, 17, 30, 200});
    centered(initials(s), int(p.x), y + int(a*.34f), max(10, int(a*.29f)), ink);
}

static Color ratingColor(int n) {
    return n >= 85 ? gold:n >= 75 ? accent:Color{151, 177, 207, 255};
}

static void metric(string label, int val, int x, int y, int w) {
    tile(x, y, w, 116);
    DrawRectangle(x + 12, y + 14, 4, 86, accent);
    txt(label, x + 25, y + 18, 16, muted);
    txt(to_string(val), x + 25, y + 47, 46, ink);
}

static void strength(string label, int val, int x, int y, int w) {
    txt(label, x, y, 18, muted);
    txt(to_string(val), x + w - 35, y, 18, ratingColor(val));
    DrawRectangleRounded({float(x), float(y + 30), float(w), 9}, 1, 6, edge);
    DrawRectangleRounded({float(x), float(y + 30), float(w)*clamp(val, 0, 100) / 100.f, 9}, 1, 6, ratingColor(val));
}

static void pitch(int x, int y, int w, int h) {
    // All match coordinates remain identical to the simulation.
    DrawRectangle(x - 16, y - 13, w + 32, h + 26,{13, 35, 38, 255});
    for (int i = 0; i<18;++i)DrawRectangle(x + i*w / 18, y,(i + 1)*w / 18 - i*w / 18, h, i % 2 ? Color{37, 119, 77, 255}:Color{43, 132, 84, 255});
    for (int i = 0; i<100;++i) {
        int px = x +(i*131 + 37) % max(1, w), py = y +(i*71 + 19) % max(1, h);
        DrawPixel(px, py,{122, 187, 116, 95});
    }

    Color marking ={220, 241, 220, 220};
    DrawRectangleLinesEx({float(x), float(y), float(w), float(h)}, 2, marking);
    DrawLineEx({float(x + w / 2), float(y)},{float(x + w / 2), float(y + h)}, 2, marking);
    int cy = y + h / 2, boxH = h*44 / 100, boxW = w / 6, smallH = h*23 / 100, smallW = w / 18;
    DrawCircleLines(x + w / 2, cy, h*.135f, marking);
    DrawCircle(x + w / 2, cy, 2.5f, marking);
    for (int a = 0; a<2;++a) {
        int gx = a ? x + w:x, d = a ? -1:1;
        int bx = a ? gx - boxW:gx, sx = a ? gx - smallW:gx;
        DrawRectangleLinesEx({float(bx), float(cy - boxH / 2), float(boxW), float(boxH)}, 2, marking);
        DrawRectangleLinesEx({float(sx), float(cy - smallH / 2), float(smallW), float(smallH)}, 1.5f, marking);
        DrawCircle(gx + d*w*.105f, cy, 2.5f, marking);
        int goalH = h == 530 ? 70:max(28, h*70 / 530), netX = a ? gx:gx - 12;
        DrawRectangle(netX, cy - goalH / 2, 12, goalH,{190, 222, 220, 65});
        for (int yy = cy - goalH / 2; yy <= cy + goalH / 2; yy += 6)DrawLine(netX, yy, netX + 12, yy,{215, 235, 232, 150});
        DrawLine(netX + 5, cy - goalH / 2, netX + 5, cy + goalH / 2,{215, 235, 232, 150});
        DrawRectangleLines(netX, cy - goalH / 2, 12, goalH, ink);
        for (int b = 0; b<2;++b) {
            int yy = b ? y + h:y;
            DrawLine(gx, yy, gx, yy +(b ? -9:9), gold);
        }
    }

}

static void shirt(Vector2 p, Color color, int number, bool carrier = false) {
    float x = p.x, y = p.y;
    if (carrier) {
        DrawCircleV(p, 19,{252, 213, 86, 100});
        DrawCircleLines(int(x), int(y), 20, gold);
    }

    DrawEllipse(int(x + 3), int(y + 12), 12, 5,{0, 0, 0, 85});
    DrawRectangleRounded({x - 8, y + 7, 16, 7}, .35f, 4,{16, 25, 38, 255});
    DrawRectangleRounded({x - 10, y - 10, 20, 22}, .25f, 4, color);
    DrawRectangleRounded({x - 16, y - 8, 8, 11}, .35f, 4, color);
    DrawRectangleRounded({x + 8, y - 8, 8, 11}, .35f, 4, color);
    DrawLineEx({x - 9, y + 3},{x + 9, y + 3}, 2,{255, 255, 255, 100});
    DrawCircleV({x, y - 13}, 4.5f,{234, 194, 156, 255});
    centered(to_string(number), int(x), int(y) - 7, 12, WHITE);
}

static string shortName(const string& s) {
    size_t p = s.find_last_of(' ');
    return p == string::npos ? s:s.substr(p + 1);
}

static void nameTag(const string& s, Vector2 p) {
    string n = cut(s, 120, 14);
    int w = tw(n, 14) + 12, x = clamp(int(p.x) - w / 2, 280, 1230 - w), y = clamp(int(p.y) + 21, 156, 665);
    DrawRectangleRounded({float(x), float(y), float(w), 20}, .35f, 4,{10, 18, 29, 235});
    centered(n, x + w / 2, y + 2, 14, gold);
}

static void trophy(int x, int y, int scale) {
    float s = float(scale);
    Color c = gold;
    DrawCircleLines(x - int(s*.55f), y + int(s*.1f), s*.28f, c);
    DrawCircleLines(x + int(s*.55f), y + int(s*.1f), s*.28f, c);
    DrawRectangleRounded({x - s*.55f, y - s*.25f, s*1.1f, s*.88f}, .45f, 10, c);
    DrawRectangle(x - int(s*.10f), y + int(s*.53f), int(s*.20f), int(s*.38f), c);
    DrawRectangleRounded({x - s*.42f, y + s*.85f, s*.84f, s*.18f}, .25f, 4, c);
}
