#include "Mesh.h"
#include <glm/glm.hpp>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include <cmath>
#include <fstream>
#include <sstream>
#include <iostream>
#include <unordered_map>
#include <algorithm>

using namespace glm;

// ---- GL helpers ----

Mesh::~Mesh() {
    if (vao_) glDeleteVertexArrays(1, &vao_);
    if (vbo_) glDeleteBuffers(1, &vbo_);
    if (ebo_) glDeleteBuffers(1, &ebo_);
}

bool Mesh::init(const MeshData& data) {
    if (vao_) { glDeleteVertexArrays(1, &vao_); glDeleteBuffers(1,&vbo_); glDeleteBuffers(1,&ebo_); }

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glGenBuffers(1, &ebo_);

    glBindVertexArray(vao_);

    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER,
                 data.vertices.size() * sizeof(Vertex),
                 data.vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 data.indices.size() * sizeof(unsigned int),
                 data.indices.data(), GL_STATIC_DRAW);

    // position
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, position));
    // normal
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));
    // texcoord
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, texCoord));

    glBindVertexArray(0);

    indexCount_ = (GLsizei)data.indices.size();
    return true;
}

void Mesh::draw() const {
    if (!vao_) return;
    glBindVertexArray(vao_);
    glDrawElements(GL_TRIANGLES, indexCount_, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}

// ---- Primitives ----

MeshData Mesh::makeSphere(int rings, int sectors) {
    MeshData d;
    const float pi  = (float)M_PI;
    const float tau = 2.0f * pi;

    for (int r = 0; r <= rings; ++r) {
        float phi   = pi * r / rings;
        float sinPhi= std::sin(phi);
        float cosPhi= std::cos(phi);
        for (int s = 0; s <= sectors; ++s) {
            float theta   = tau * s / sectors;
            float sinTheta= std::sin(theta);
            float cosTheta= std::cos(theta);

            Vertex v;
            v.normal   = vec3(sinPhi*cosTheta, cosPhi, sinPhi*sinTheta);
            v.position = v.normal * 0.5f;  // radius = 0.5 so scale drives actual size
            v.texCoord = vec2((float)s/sectors, 1.0f-(float)r/rings);
            d.vertices.push_back(v);
        }
    }

    for (int r = 0; r < rings; ++r) {
        for (int s = 0; s < sectors; ++s) {
            unsigned int a = r*(sectors+1)+s;
            unsigned int b = a+1;
            unsigned int c = (r+1)*(sectors+1)+s;
            unsigned int e = c+1;
            d.indices.insert(d.indices.end(), {a,c,b, b,c,e});
        }
    }
    return d;
}

MeshData Mesh::makeBox() {
    MeshData d;
    // half-extent 0.5 in each axis; scale drives actual size
    const vec3 faces[6][4] = {
        {{ 0.5f,-0.5f,-0.5f},{ 0.5f, 0.5f,-0.5f},{ 0.5f, 0.5f, 0.5f},{ 0.5f,-0.5f, 0.5f}}, // +X
        {{-0.5f,-0.5f, 0.5f},{-0.5f, 0.5f, 0.5f},{-0.5f, 0.5f,-0.5f},{-0.5f,-0.5f,-0.5f}}, // -X
        {{-0.5f, 0.5f,-0.5f},{ 0.5f, 0.5f,-0.5f},{ 0.5f, 0.5f, 0.5f},{-0.5f, 0.5f, 0.5f}}, // +Y
        {{-0.5f,-0.5f, 0.5f},{ 0.5f,-0.5f, 0.5f},{ 0.5f,-0.5f,-0.5f},{-0.5f,-0.5f,-0.5f}}, // -Y
        {{-0.5f,-0.5f,-0.5f},{ 0.5f,-0.5f,-0.5f},{ 0.5f, 0.5f,-0.5f},{-0.5f, 0.5f,-0.5f}}, // -Z
        {{ 0.5f,-0.5f, 0.5f},{ -0.5f,-0.5f, 0.5f},{-0.5f, 0.5f, 0.5f},{ 0.5f, 0.5f, 0.5f}} // +Z
    };
    const vec3 normals[6] = {{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,-1},{0,0,1}};
    const vec2 uvs[4] = {{0,0},{1,0},{1,1},{0,1}};

    for (int f = 0; f < 6; ++f) {
        unsigned int base = (unsigned int)d.vertices.size();
        for (int i = 0; i < 4; ++i) {
            Vertex v; v.position = faces[f][i]; v.normal = normals[f]; v.texCoord = uvs[i];
            d.vertices.push_back(v);
        }
        d.indices.insert(d.indices.end(), {base,base+1,base+2, base,base+2,base+3});
    }
    return d;
}

MeshData Mesh::makeCylinder(int seg) {
    MeshData d;
    const float pi  = (float)M_PI;
    const float tau = 2.0f * pi;

    // sides
    for (int i = 0; i <= seg; ++i) {
        float a = tau * i / seg;
        float cx = std::cos(a), cz = std::sin(a);
        Vertex v;
        v.normal   = vec3(cx, 0, cz);
        v.texCoord = vec2((float)i/seg, 0);
        v.position = vec3(cx*0.5f, -0.5f, cz*0.5f);
        d.vertices.push_back(v);
        v.texCoord = vec2((float)i/seg, 1);
        v.position = vec3(cx*0.5f, 0.5f, cz*0.5f);
        d.vertices.push_back(v);
    }
    for (int i = 0; i < seg; ++i) {
        unsigned b = i*2;
        d.indices.insert(d.indices.end(), {b,b+1,b+2, b+1,b+3,b+2});
    }

    // caps
    auto addCap = [&](float y, float ny) {
        unsigned center = (unsigned)d.vertices.size();
        Vertex v; v.position={0,y,0}; v.normal={0,ny,0}; v.texCoord={0.5f,0.5f};
        d.vertices.push_back(v);
        unsigned first = center+1;
        for (int i = 0; i <= seg; ++i) {
            float a = tau*i/seg;
            v.position = {std::cos(a)*0.5f, y, std::sin(a)*0.5f};
            v.texCoord = {std::cos(a)*0.5f+0.5f, std::sin(a)*0.5f+0.5f};
            d.vertices.push_back(v);
        }
        for (int i = 0; i < seg; ++i) {
            if (ny > 0) d.indices.insert(d.indices.end(), {center,first+i+1,first+i});
            else        d.indices.insert(d.indices.end(), {center,first+i,first+i+1});
        }
    };
    addCap(-0.5f,-1.f);
    addCap( 0.5f, 1.f);
    return d;
}

MeshData Mesh::makeCone(int seg) {
    MeshData d;
    const float tau = 2.0f * (float)M_PI;
    float rSlant    = std::sqrt(0.5f*0.5f + 1.0f); // slant for normal

    // sides
    unsigned apex = (unsigned)d.vertices.size();
    { Vertex v; v.position={0,0.5f,0}; v.normal={0,1,0}; v.texCoord={0.5f,1}; d.vertices.push_back(v); }

    unsigned ringStart = (unsigned)d.vertices.size();
    for (int i = 0; i <= seg; ++i) {
        float a = tau*i/seg;
        float cx= std::cos(a), cz= std::sin(a);
        Vertex v;
        v.position = {cx*0.5f,-0.5f,cz*0.5f};
        v.normal   = normalize(vec3(cx, 0.5f/rSlant, cz));
        v.texCoord = {(float)i/seg, 0};
        d.vertices.push_back(v);
    }
    for (int i = 0; i < seg; ++i)
        d.indices.insert(d.indices.end(), {apex, ringStart+i+1, ringStart+i});

    // bottom cap
    unsigned cc = (unsigned)d.vertices.size();
    { Vertex v; v.position={0,-0.5f,0}; v.normal={0,-1,0}; v.texCoord={0.5f,0.5f}; d.vertices.push_back(v); }
    unsigned bf = cc+1;
    for (int i = 0; i <= seg; ++i) {
        float a=tau*i/seg;
        Vertex v; v.position={std::cos(a)*0.5f,-0.5f,std::sin(a)*0.5f};
        v.normal={0,-1,0}; v.texCoord={std::cos(a)*0.5f+0.5f,std::sin(a)*0.5f+0.5f};
        d.vertices.push_back(v);
    }
    for (int i=0;i<seg;++i)
        d.indices.insert(d.indices.end(),{cc,bf+i,bf+i+1});
    return d;
}

MeshData Mesh::makeCapsule(int seg, int rings) {
    // Approximation: stretched sphere
    MeshData d = makeSphere(rings*2, seg);
    for (auto& v : d.vertices)
        v.position.y += (v.position.y > 0 ? 0.25f : -0.25f);
    return d;
}

MeshData Mesh::makeGrid(int halfSize, float spacing) {
    MeshData d;
    for (int i = -halfSize; i <= halfSize; ++i) {
        float fi = (float)i * spacing;
        float fh = (float)halfSize * spacing;
        // Along X
        Vertex v; v.normal={0,1,0}; v.texCoord={0,0};
        v.position = {-fh, 0, fi}; d.vertices.push_back(v);
        v.position = { fh, 0, fi}; d.vertices.push_back(v);
        // Along Z
        v.position = {fi, 0, -fh}; d.vertices.push_back(v);
        v.position = {fi, 0,  fh}; d.vertices.push_back(v);
    }
    for (unsigned i = 0; i < (unsigned)d.vertices.size(); i+=2)
        d.indices.insert(d.indices.end(), {i, i+1});
    return d;
}

// ---- OBJ Loader ----

bool Mesh::loadOBJ(const std::string& path) {
    std::vector<vec3> pos, nrm;
    std::vector<vec2> uv;
    MeshData d;

    std::ifstream f(path);
    if (!f) { std::cerr << "[Mesh] Cannot open OBJ: " << path << "\n"; return false; }

    std::string line;
    struct Key { int p,t,n; bool operator==(const Key& o)const{return p==o.p&&t==o.t&&n==o.n;} };
    struct KeyHash { size_t operator()(const Key& k)const{return std::hash<long long>()(((long long)k.p<<20|(long long)k.t)<<20|k.n);} };
    std::unordered_map<Key,unsigned,KeyHash> indexMap;

    while (std::getline(f, line)) {
        std::istringstream ss(line);
        std::string tok; ss >> tok;
        if (tok == "v")  { vec3 v; ss>>v.x>>v.y>>v.z; pos.push_back(v); }
        else if (tok == "vn") { vec3 n; ss>>n.x>>n.y>>n.z; nrm.push_back(n); }
        else if (tok == "vt") { vec2 t; ss>>t.x>>t.y; uv.push_back(t); }
        else if (tok == "f")  {
            std::vector<unsigned> faceIndices;
            std::string token;
            while (ss >> token) {
                int pi=0,ti=0,ni=0;
                // try v/vt/vn then v//vn then v
                if (sscanf(token.c_str(),"%d/%d/%d",&pi,&ti,&ni) != 3) {
                    if (sscanf(token.c_str(),"%d//%d",&pi,&ni) != 2) {
                        sscanf(token.c_str(),"%d",&pi);
                        ti=0; ni=0;
                    }
                }
                Key k{pi-1,ti-1,ni-1};
                auto it = indexMap.find(k);
                if (it == indexMap.end()) {
                    Vertex v;
                    v.position = (pi>0 && pi<=(int)pos.size()) ? pos[pi-1] : vec3(0);
                    v.normal   = (ni>0 && ni<=(int)nrm.size()) ? nrm[ni-1] : vec3(0,1,0);
                    v.texCoord = (ti>0 && ti<=(int)uv.size())  ? uv[ti-1]  : vec2(0);
                    unsigned idx = (unsigned)d.vertices.size();
                    d.vertices.push_back(v);
                    indexMap[k] = idx;
                    faceIndices.push_back(idx);
                } else {
                    faceIndices.push_back(it->second);
                }
            }
            // fan triangulation
            for (int i = 1; i+1 < (int)faceIndices.size(); ++i)
                d.indices.insert(d.indices.end(), {faceIndices[0],faceIndices[i],faceIndices[i+1]});
        }
    }

    return init(d);
}
