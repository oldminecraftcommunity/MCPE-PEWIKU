#ifndef NET_MINECRAFT_WORLD_LEVEL__GrassColor_H__
#define NET_MINECRAFT_WORLD_LEVEL__GrassColor_H__

// The colour of grass and of reeds differs a little from place to place, by the noise of MCPE 0.11
class GrassColor
{
public:
    // The colour of grass on average
    static constexpr int Default = 0x87CD49; // MCPE 0.8.1

    // The colour as it is in the column x, z. All its channels differ by the same amount.
    static int vary(int color, int x, int z);
};

#endif /*NET_MINECRAFT_WORLD_LEVEL__GrassColor_H__*/
