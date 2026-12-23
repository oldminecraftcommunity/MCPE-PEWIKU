#ifndef NET_MINECRAFT_CLIENT_RENDERER__TextureData_H__
#define NET_MINECRAFT_CLIENT_RENDERER__TextureData_H__

struct TextureData {
	TextureData()
	:	w(0),
		h(0),
		data(nullptr),
        numBytes(0),
		transparent(true),
		memoryHandledExternally(false),
        identifier(-1)
	{}

	int w, h;
	unsigned char* data;
    int numBytes;
	bool transparent;
	bool memoryHandledExternally;

    int identifier; 
};

#endif /*NET_MINECRAFT_CLIENT_RENDERER__Textures_H__*/
