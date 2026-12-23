#ifndef NET_MINECRAFT_CLIENT_RENDERER__VertexDecl_H__
#define NET_MINECRAFT_CLIENT_RENDERER__VertexDecl_H__

struct VertexDeclPTC {
    GLfloat x, y, z;
    GLfloat u, v;
    GLuint color;
    GLshort light[2]; // See LightTexture
};

struct VertexDeclPTCN {
    GLfloat x, y, z;
    GLfloat u, v;
    GLuint color;
    GLuint normal;
};

#endif /*#ifndef NET_MINECRAFT_CLIENT_RENDERER__VertexDecl_H__ */
