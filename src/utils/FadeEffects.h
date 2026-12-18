#pragma once

#include "Arduboy2Ext.h"

class FadeEffects {

    private:
        uint8_t fadeWidth = WIDTH;

    public:	

        void complete(void) {
            this->fadeWidth = 0;
        }

        void reset(void) {
            this->fadeWidth = WIDTH;
        }

        bool isComplete(void) const {
            return (this->fadeWidth == 0);
        }

        void update(void) {

            if (this->fadeWidth >= 3){
                this->fadeWidth = this->fadeWidth - 3;
            }
            else {
                this->fadeWidth = 0;
            }

        }

        // The Arduboy wiped alternate rows in from both sides: CH::fade does it
        // in the framebuffer.
        void draw(Arduboy2Ext & arduboy) const {

            (void)arduboy;
            CH::fade(this->fadeWidth);

        }

};
