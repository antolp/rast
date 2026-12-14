// ObjLoader.cpp (new function)
#include "ObjLoader.hpp"
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include <cstdlib>
#include <cctype>
#include <iostream>

namespace rst {

static inline void stripComment(std::string& s) {
	std::string::size_type p = s.find('#');
	if (p != std::string::npos) s.erase(p);
}
static inline bool isBlankLine(const std::string& s) {
	for (size_t i=0;i<s.size();++i) if (!std::isspace((unsigned char)s[i])) return false;
	return true;
}
static bool parse3d(std::istringstream& iss, double& a, double& b, double& c) { return (iss>>a>>b>>c) ? true:false; }
static bool parse2d(std::istringstream& iss, double& a, double& b) { return (iss>>a>>b) ? true:false; }

static bool fixIndex(int raw, int count, int& out) {
	int idx = (raw > 0) ? (raw - 1) : (count + raw);
	if (idx < 0 || idx >= count) return false;
	out = idx;
	return true;
}

//token must be v/vt/vn for strict mode
static bool parseFaceTokenStrict(const std::string& tok, int& rawV, int& rawVT, int& rawVN)
{
	rawV = rawVT = rawVN = 0;
	const char* s = tok.c_str();

	// find slashes
	const char* slash1 = 0;
	const char* slash2 = 0;
	for (const char* p=s; *p; ++p) { if (*p=='/') { slash1 = p; break; } }
	if (!slash1) return false;
	for (const char* p=slash1+1; *p; ++p) { if (*p=='/') { slash2 = p; break; } }
	if (!slash2) return false;

	// reject v//vn (missing vt)
	if (slash2 == slash1 + 1) return false;

	// parse v
	{
		char buf[64];
		size_t len = (size_t)(slash1 - s);
		if (len == 0) return false;
		if (len >= sizeof(buf)) len = sizeof(buf)-1;
		for (size_t i=0;i<len;++i) buf[i]=s[i];
		buf[len]=0;
		char* ep=0;
		long v = std::strtol(buf,&ep,10);
		if (ep==buf) return false;
		rawV = (int)v;
	}
	// parse vt
	{
		char buf[64];
		size_t len = (size_t)(slash2 - (slash1+1));
		if (len == 0) return false;
		if (len >= sizeof(buf)) len = sizeof(buf)-1;
		for (size_t i=0;i<len;++i) buf[i]=slash1[1+(int)i];
		buf[len]=0;
		char* ep=0;
		long v = std::strtol(buf,&ep,10);
		if (ep==buf) return false;
		rawVT = (int)v;
	}
	// parse vn
	{
		const char* p = slash2 + 1;
		if (*p == 0) return false;
		char* ep=0;
		long v = std::strtol(p,&ep,10);
		if (ep==p) return false;
		rawVN = (int)v;
	}
	return true;
}

struct VertexKey {
	int v, vt, vn; // all 0-based
	VertexKey() : v(-1), vt(-1), vn(-1) {}
	VertexKey(int pv,int pvt,int pvn) : v(pv), vt(pvt), vn(pvn) {}
};
static bool operator<(const VertexKey& a, const VertexKey& b) {
	if (a.v  != b.v)  return a.v  < b.v;
	if (a.vt != b.vt) return a.vt < b.vt;
	return a.vn < b.vn;
}

//wip
bool ObjLoader::loadFull(const char* path, Mesh& out) { 
	
	return loadFullStrict(path, out); 
}

bool ObjLoader::loadFullStrict(const char* path, Mesh& out)
{

	std::ifstream file(path);
	if (!file.is_open())
		return false;

	std::vector<Vec3> pos;
	std::vector<Vec2> tex;
	std::vector<Vec3> nrm;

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
			if (!parse3d(iss,x,y,z)) return false;
			pos.push_back(Vec3((float)x,(float)y,(float)z));
		}
		else if (tag == "vt")
		{
			double u,v;
			if (!parse2d(iss,u,v)) return false;
			tex.push_back(Vec2((float)u,(float)v));
		}
		else if (tag == "vn")
		{
			double x,y,z;
			if (!parse3d(iss,x,y,z)) return false;
			nrm.push_back(Vec3((float)x,(float)y,(float)z));
		}
		else if (tag == "f")
		{
			// strict: must have tex + nrm available before first face
			if (tex.empty() || nrm.empty() || pos.empty())
				return false;

			std::vector<unsigned int> faceOut;
			std::string tok;

			while (iss >> tok)
			{
				int rawV=0, rawVT=0, rawVN=0;
				if (!parseFaceTokenStrict(tok, rawV, rawVT, rawVN))
					return false;

				int vIdx=-1, vtIdx=-1, vnIdx=-1;
				if (!fixIndex(rawV,  (int)pos.size(), vIdx))  return false;
				if (!fixIndex(rawVT, (int)tex.size(), vtIdx)) return false;
				if (!fixIndex(rawVN, (int)nrm.size(), vnIdx)) return false;

				VertexKey key(vIdx, vtIdx, vnIdx);
				std::map<VertexKey, unsigned int>::iterator it = dedup.find(key);

				if (it != dedup.end())
				{
					faceOut.push_back(it->second);
				}
				else
				{
					Vertex vv;
					vv.position = pos[(size_t)vIdx];
					vv.uv       = tex[(size_t)vtIdx];

					// normalize once at load (cheap + safer)
					Vec3 nn = nrm[(size_t)vnIdx];
					const float lsq = nn.lengthSquared();
					if (lsq > 1e-20f) nn = nn * (1.0f / std::sqrt(lsq));
					vv.normal = nn;

					const unsigned int newIndex = (unsigned int)out.vertices.size();
					out.vertices.push_back(vv);
					dedup.insert(std::make_pair(key, newIndex));
					faceOut.push_back(newIndex);
				}

			}

			if (faceOut.size() < 3) return false;

			// fan triangulation
			for (size_t i = 1; i + 1 < faceOut.size(); ++i)
			{
				out.indices.push_back(faceOut[0]);
				out.indices.push_back(faceOut[i]);
				out.indices.push_back(faceOut[i + 1]);
			}
		}
	}

	// strict: if we loaded nothing meaningful, fail
	if (out.vertices.empty() || out.indices.empty())
		return false;

	return true;
}

} // namespace rst
