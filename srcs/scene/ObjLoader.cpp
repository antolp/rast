//from my parse_obj.c, written in 2025 for 42's miniRT
#include "ObjLoader.hpp"
#include "Vec2.hpp"
#include "Vec3.hpp"
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cstdlib>
#include <iostream>

// namespace rst {

// //strip comments starting at '#'
// static inline void stripComment(std::string& s)
// {
//     std::string::size_type p = s.find('#');
//     if (p != std::string::npos) s.erase(p);
// }

// //parse 3 double/floats from stream
// static bool parse3(std::istringstream& iss, double& a, double& b, double& c)
// {
//     return (iss >> a >> b >> c) ? true : false;
// }

// //read leading signed int from token up to first '/' or end
// static bool parseLeadingInt(const char* s, int& out)
// {
//     if (!s) return false;
//     char* end = 0;
//     long v = std::strtol(s, &end, 10);
//     if (end == s) return false; // no digits
//     out = (int)v;
//     return true;
// }

// // OBJ index to 0-based index (negative indices)
// static bool fixIndex(int raw, int vcount, int& out)
// {
//     int idx = 0;
//     if (raw > 0) idx = raw - 1;
//     else         idx = vcount + raw; //raw -> negative
//     if (idx < 0 || idx >= vcount) return false;
//     out = idx;
//     return true;
// }

// bool ObjLoader::loadSimple(const char* path, Mesh& out)
// {
//     std::ifstream file(path);
//     if (!file.is_open())
//         return false;

//     std::vector<Vec3> positions;
//     std::vector<unsigned int> indices;

//     std::string line;
//     while (std::getline(file, line))
//     {
//         stripComment(line);

//         bool any = false;
//         for (size_t i = 0; i < line.size(); ++i) {
//             if (line[i] != ' ' && line[i] != '\t' && line[i] != '\r' && line[i] != '\n') { any = true; break; }
//         }
//         if (!any) continue;

//         std::istringstream iss(line);
//         std::string tag;
//         iss >> tag;
//         if (!iss) continue;

//         if (tag == "v")
//         {
//             double x, y, z;
//             if (!parse3(iss, x, y, z)) continue;
//             positions.push_back(Vec3((float)x, (float)y, (float)z));
//         }
//         else if (tag == "f")
//         {
//             // collect face vertex indices (position indices)
//             std::vector<int> face;
//             std::string tok;
//             while (iss >> tok)
//             {
//                 int raw = 0;
//                 int idx = 0;
//                 if (!parseLeadingInt(tok.c_str(), raw)) { face.clear(); break; }
//                 if (!fixIndex(raw, (int)positions.size(), idx)) { face.clear(); break; }
//                 face.push_back(idx);
//             }

//             if (face.size() < 3) continue;

//             //(0,i,i+1) 
//             for (size_t i = 1; i + 1 < face.size(); ++i)
//             {
//                 indices.push_back((unsigned int)face[0]);
//                 indices.push_back((unsigned int)face[i]);
//                 indices.push_back((unsigned int)face[i + 1]);
//             }
//         }
//         // else ignore: vt, vn, usemtl, mtllib, o, g...
//     }

//     // Build Mesh: vertices = positions (1:1), indices as built.
//     out.vertices.clear();
//     out.indices.clear();

//     out.vertices.resize(positions.size());
//     for (size_t i = 0; i < positions.size(); ++i)
//     {
//         Vertex v;
//         v.position = positions[i];
//         // v.normal left as default (0,0,1) for now
//         // v.color  left as default (white) for now
//         out.vertices[i] = v;
//     }

//     out.indices = indices;
//     return true;
// }

// } // namespace rst

#include "ObjLoader.hpp"

#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <cstdlib>  // strtol, strtod
#include <cctype>   // isspace

namespace rst {

// ---------- small helpers ----------
static inline void stripComment(std::string& s)
{
    std::string::size_type p = s.find('#');
    if (p != std::string::npos) s.erase(p);
}

static inline bool isBlankLine(const std::string& s)
{
    for (size_t i = 0; i < s.size(); ++i)
        if (!std::isspace((unsigned char)s[i])) return false;
    return true;
}

static bool parse3d(std::istringstream& iss, double& a, double& b, double& c)
{
    return (iss >> a >> b >> c) ? true : false;
}

static bool parse2d(std::istringstream& iss, double& a, double& b)
{
    return (iss >> a >> b) ? true : false;
}

// OBJ index fix: raw is 1-based, can be negative
static bool fixIndex(int raw, int count, int& out)
{
    int idx = 0;
    if (raw > 0) idx = raw - 1;
    else         idx = count + raw; // raw negative: -1 means last
    if (idx < 0 || idx >= count) return false;
    out = idx;
    return true;
}

// Parse an int from substring [p, end) (may be empty -> "missing")
static bool parseIntSubstr(const char* p, const char* end, int& out)
{
    if (!p || p >= end) return false; // empty => missing
    char buf[64];
    size_t len = (size_t)(end - p);
    if (len >= sizeof(buf)) len = sizeof(buf) - 1;
    for (size_t i = 0; i < len; ++i) buf[i] = p[i];
    buf[len] = '\0';

    char* ep = 0;
    long v = std::strtol(buf, &ep, 10);
    if (ep == buf) return false;
    out = (int)v;
    return true;
}

// Parse one face corner token into raw indices (may be missing vt/vn).
// token forms: v | v/vt | v//vn | v/vt/vn
static bool parseFaceToken(const std::string& tok, int& rawV, int& rawVT, int& rawVN,
                           bool& hasVT, bool& hasVN)
{
    rawV = rawVT = rawVN = 0;
    hasVT = hasVN = false;

    const char* s = tok.c_str();
    const char* p0 = s;
    const char* slash1 = 0;
    const char* slash2 = 0;

    // find first slash
    for (const char* p = s; *p; ++p) {
        if (*p == '/') { slash1 = p; break; }
    }

    if (!slash1) {
        // only v
        char* end = 0;
        long v = std::strtol(s, &end, 10);
        if (end == s) return false;
        rawV = (int)v;
        return true;
    }

    // parse v part [s, slash1)
    if (!parseIntSubstr(s, slash1, rawV)) return false;

    // find second slash (if any)
    for (const char* p = slash1 + 1; *p; ++p) {
        if (*p == '/') { slash2 = p; break; }
    }

    if (!slash2) {
        // v/vt
        int tmp = 0;
        if (parseIntSubstr(slash1 + 1, s + tok.size(), tmp)) {
            rawVT = tmp; hasVT = true;
        } else {
            // "v/" is invalid-ish, treat as missing vt
            hasVT = false;
        }
        return true;
    }

    // v/vt/vn or v//vn
    // vt part: [slash1+1, slash2)
    {
        int tmp = 0;
        if (parseIntSubstr(slash1 + 1, slash2, tmp)) {
            rawVT = tmp; hasVT = true;
        } else {
            hasVT = false; // empty => missing vt
        }
    }

    // vn part: [slash2+1, end)
    {
        int tmp = 0;
        if (parseIntSubstr(slash2 + 1, s + tok.size(), tmp)) {
            rawVN = tmp; hasVN = true;
        } else {
            hasVN = false;
        }
    }

    return true;
}

// ---------- dedup key ----------
struct VertexKey
{
    int v;   // position index (0-based)
    int vt;  // texcoord index (0-based) or -1
    int vn;  // normal index (0-based) or -1

    VertexKey() : v(-1), vt(-1), vn(-1) {}
    VertexKey(int pv, int pvt, int pvn) : v(pv), vt(pvt), vn(pvn) {}
};

static bool operator<(const VertexKey& a, const VertexKey& b)
{
    if (a.v  != b.v)  return a.v  < b.v;
    if (a.vt != b.vt) return a.vt < b.vt;
    return a.vn < b.vn;
}

bool ObjLoader::loadFull(const char* path, Mesh& out)
{
	std::cout << "Parsing : \""<< path << "\".\n";
    std::ifstream file(path);
    if (!file.is_open())
	{
		std::cout << "Error : couldn't open file : \""<< path << "\".\n";
        return false;
	}

    // raw OBJ attribute arrays
    std::vector<Vec3> pos;
    std::vector<Vec2> uv;
    std::vector<Vec3> nrm;

    // output
    out.vertices.clear();
    out.indices.clear();

    std::map<VertexKey, unsigned int> dedup;

    std::string line;
    while (std::getline(file, line))
    {
        stripComment(line);
        if (isBlankLine(line)) continue;

        std::istringstream iss(line);
        std::string tag;
        iss >> tag;
        if (!iss) continue;

        if (tag == "v")
        {
            double x,y,z;
            if (!parse3d(iss, x,y,z)) continue;
            pos.push_back(Vec3((float)x,(float)y,(float)z));
        }
        else if (tag == "vt")
        {
            double u,vv;
            if (!parse2d(iss, u, vv)) continue;
            uv.push_back(Vec2((float)u,(float)vv));
        }
        else if (tag == "vn")
        {
            double x,y,z;
            if (!parse3d(iss, x,y,z)) continue;
            nrm.push_back(Vec3((float)x,(float)y,(float)z));
        }
        else if (tag == "f")
        {
            // gather the face corners (as output vertex indices after dedup)
            std::vector<unsigned int> faceOut;

            std::string tok;
            while (iss >> tok)
            {
                int rawV=0, rawVT=0, rawVN=0;
                bool hasVT=false, hasVN=false;
                if (!parseFaceToken(tok, rawV, rawVT, rawVN, hasVT, hasVN)) {
                    faceOut.clear(); break;
                }

                int vIdx = -1, vtIdx = -1, vnIdx = -1;
                if (!fixIndex(rawV, (int)pos.size(), vIdx)) { faceOut.clear(); break; }

                if (hasVT) {
                    if (!fixIndex(rawVT, (int)uv.size(), vtIdx)) { faceOut.clear(); break; }
                } else vtIdx = -1;

                if (hasVN) {
                    if (!fixIndex(rawVN, (int)nrm.size(), vnIdx)) { faceOut.clear(); break; }
                } else vnIdx = -1;

                VertexKey key(vIdx, vtIdx, vnIdx);

                std::map<VertexKey, unsigned int>::iterator it = dedup.find(key);
                if (it != dedup.end())
                {
                    faceOut.push_back(it->second);
                }
                else
                {
                    // create a new vertex in out.vertices
                    Vertex vv;
                    vv.position = pos[(size_t)vIdx];

                    if (vnIdx >= 0) vv.normal = nrm[(size_t)vnIdx];
                    // else leave default (or compute later)

                    // If you added Vec2 uv to Vertex, fill it:
                    // vv.uv = (vtIdx >= 0) ? uv[(size_t)vtIdx] : Vec2(0.f, 0.f);

                    // color left as default or set here
                    // vv.color = 0xFFFFFFFFu;

                    const unsigned int newIndex = (unsigned int)out.vertices.size();
                    out.vertices.push_back(vv);
                    dedup.insert(std::make_pair(key, newIndex));
                    faceOut.push_back(newIndex);
                }
            }

            if (faceOut.size() < 3) continue;

            // fan triangulation
            for (size_t i = 1; i + 1 < faceOut.size(); ++i)
            {
                out.indices.push_back(faceOut[0]);
                out.indices.push_back(faceOut[i]);
                out.indices.push_back(faceOut[i + 1]);
            }
        }
        // ignore: o, g, s, usemtl, mtllib...
    }

    return true;
}

} // namespace rst


