#pragma once
#include "rules.h"
#include <GLES3/gl3.h>
namespace pfh::tap
{
// Batch stage-space triangles in a single draw. GL objects belong to the surface context.
class Stage
{
    struct Vertex
    {
        float x, y, r, g, b;
    };
    std::vector<Vertex> vertices;
    GLuint program = 0, buffer = 0;
    bool init()
    {
        program = glCreateProgram();
        auto attach = [&](GLenum type, const char *src) {
            auto shader = glCreateShader(type);
            glShaderSource(shader, 1, &src, nullptr);
            glCompileShader(shader);
            glAttachShader(program, shader);
            glDeleteShader(shader);
        };
        attach(GL_VERTEX_SHADER, R"(#version 300 es
layout(location=0) in vec2 xy;
layout(location=1) in vec3 rgb;
out vec3 shade;
void main(){gl_Position=vec4(xy.x/800.-1.,1.-xy.y/450.,0.,1.);shade=rgb;})");
        attach(GL_FRAGMENT_SHADER, R"(#version 300 es
precision mediump float;
in vec3 shade;
out vec4 color;
void main(){color=vec4(shade,1.);})");
        glLinkProgram(program);
        GLint ok = 0;
        glGetProgramiv(program, GL_LINK_STATUS, &ok);
        if (!ok)
        {
            glDeleteProgram(program);
            program = 0;
            return false;
        }
        glGenBuffers(1, &buffer);
        return true;
    }
    void bar(Pose p, double w, double h, int color, double offset = 0)
    {
        double a = std::cos(p.angle), b = std::sin(p.angle);
        for (int k : {0, 1, 2, 2, 1, 3})
        {
            double x = k & 1 ? w / 2 : -w / 2, y = (k & 2 ? h / 2 : -h / 2) + offset;
            vertices.push_back({float(p.x + x * a - y * b), float(p.y + x * b + y * a), float(color >> 16) / 255,
                                float(color >> 8 & 255) / 255, float(color & 255) / 255});
        }
    }

  public:
    bool draw(const Chart &c, const Statistics &r, int64_t t, bool pulse)
    {
        if (!program && !init())
            return false;
        vertices.clear();
        for (int l : {1, 2})
        {
            auto p = c.pose(l, t);
            bar(p, 656, 14, 0x1e4857);
            bar(p, 656, pulse ? 7 : 4, l == 1 ? 0x70edcf : 0x86bcff);
            for (int i : {-1, 1})
                bar({p.x + i * 328 * std::cos(p.angle), p.y + i * 328 * std::sin(p.angle), p.angle}, 6, 28, 0xaccfde);
        }
        for (auto it = c.notes.rbegin(); it != c.notes.rend(); ++it)
        {
            auto &n = *it;
            if (r.hit.count(n.id) || n.t - t > 1600 * ms || std::max(n.tail, n.t) + windowNs < t)
                continue;
            auto target = c.target(n, t);
            double d = (n.t - t) * 520. / 1e9;
            if (n.kind == Hold)
                d = std::max(0., d);
            auto p = c.target(n, t, d);
            if (d < 480)
            {
                for (int j = 0; j < 24; ++j)
                {
                    auto a = j * 6.2831853 / 24;
                    bar({target.x + 64 * std::cos(a), target.y + 64 * std::sin(a), a}, d < 64 ? 6 : 3, 14,
                        d < 64 ? 0xf5ffff : 0x54849c);
                }
            }
            switch (n.kind)
            {
            case Tap:
                bar(p, 126, 34, 0x338eb6);
                bar(p, 118, 22, 0x9befff);
                break;
            case Drag:
                p.angle += .785398;
                bar(p, 62, 62, 0xffcb68);
                bar(p, 32, 32, 0x674527);
                break;
            case Flick:
                for (double side : {-1., 1.})
                {
                    auto a = p.angle;
                    bar({p.x + side * 24 * std::cos(a), p.y + side * 24 * std::sin(a), a + side * .63}, 70, 24,
                        0xff83ae);
                }
                bar(p, 24, 44, 0xff83ae, 22);
                break;
            case Hold: {
                auto len = std::max(0., (n.tail - t) * 520. / 1e9 - d);
                bar(p, 58, len, 0x7252aa, -n.side * len / 2);
                bar(p, 12, len, 0xd1bbff, -n.side * len / 2);
                bar(p, 112, 44, 0xcda4ff);
                bar(p, 84, 12, 0xffffff);
                break;
            }
            }
        }
        glUseProgram(program);
        glBindBuffer(GL_ARRAY_BUFFER, buffer);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STREAM_DRAW);
        glEnableVertexAttribArray(0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), nullptr);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void *>(2 * sizeof(float)));
        glDrawArrays(GL_TRIANGLES, 0, vertices.size());
        return true;
    }
};
} // namespace pfh::tap
