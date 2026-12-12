#include "HeaderButton.h"
#include "../../../Minecraft.h"
#include "../../Font.h"
#include "../../../../locale/I18n.h"

namespace Touch {

HeaderButton::HeaderButton(int id, bool alignRight)
	: TButton(id, 4, 4, 38, 18, ""), alignRight(alignRight) {}

void HeaderButton::setMsg(Minecraft* mc, const std::string& key, int screenWidth) {
	msg = I18n::get(key);
	width = mc->font->width(msg) + 10;
	x = alignRight ? screenWidth - 4 - width : 4;
}

}
