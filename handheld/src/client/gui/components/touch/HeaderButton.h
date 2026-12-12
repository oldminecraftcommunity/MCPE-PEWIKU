#pragma once

#include "TButton.h"

namespace Touch {

// Header actions are sized from their translated label. Right-aligned actions
// keep the same outer margin when a new translation changes the width.
class HeaderButton : public TButton {
public:
	explicit HeaderButton(int id, bool alignRight = false);
	void setMsg(Minecraft* mc, const std::string& key, int screenWidth);

private:
	bool alignRight;
};

}
