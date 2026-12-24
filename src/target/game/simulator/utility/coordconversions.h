#ifndef TARGET_GAME_SIMULATOR_UTILITY_COORDCONVERSIONS_H
#define TARGET_GAME_SIMULATOR_UTILITY_COORDCONVERSIONS_H

class EMat4;
class EVec3;
class FTilePt;
class StringBuffer;

EMat4 ObjectRotationTf(int dir);
EVec3 IsoFracsToWorld(const float& x, const float& y, const float& z = 0.0f);
FTilePt WorldToIso(const EVec3& inLoc);
float AltToIso(const float& inAlt);
float IsoToAlt(const float& inIso);
float AltToWorld(const float& inAlt);
float WorldToAlt(const float& inWorld);
EVec3 IsoToWorld(const EVec3& inLoc);
EVec3 IsoToWorld(const FTilePt& inLoc, const float& inAlt = 0.0f);
signed short GetObjectDirectionFromWorldDirectionVector(const EVec3& v3Direction);
EVec3 GetWorldDirectionVectorFromObjectDirection(short dir);
float IsoDistance(const FTilePt& inPt1, const FTilePt& inPt2);
void AltToString(const float& inAlt, StringBuffer& outString);
void IsoToString(const FTilePt& inLoc, StringBuffer& outString);

#endif
