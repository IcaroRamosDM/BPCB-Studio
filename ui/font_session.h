#pragma once

// Exclusivo da sessão gráfica X11, criada antes das janelas e destruída depois delas.
class FontSession final {
public:
    FontSession();
    ~FontSession();
    FontSession(const FontSession &) = delete;
    FontSession &operator=(const FontSession &) = delete;

    bool ready() const {
        return initialized;
    }

private:
    bool initialized;
};
