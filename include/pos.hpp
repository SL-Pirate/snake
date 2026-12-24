//
// Created by slpirate on 12/24/26.
//

#pragma once

class Pos {
    int x;
    int y;

public:
    Pos(int x, int y);

    [[nodiscard]] int getX() const;

    [[nodiscard]] int getY() const;

    bool operator==(const Pos&) const = default;   // C++20: memberwise comparison
};
