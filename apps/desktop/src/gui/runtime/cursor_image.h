#ifndef STEERDESK_GUI_CURSOR_IMAGE_H_
#define STEERDESK_GUI_CURSOR_IMAGE_H_

#include <string>

#include <remote_action.h>

#include <remote_cursor_bitmap.h>

namespace steerdesk {

uint64_t CursorImageId(const CapturedCursorImage& image);
std::string EncodeCursorImage(const CapturedCursorImage& image, uint64_t id);

}  // namespace steerdesk

#endif
