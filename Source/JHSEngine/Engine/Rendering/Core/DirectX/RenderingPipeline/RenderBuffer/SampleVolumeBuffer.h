#pragma once
#include "Core/RenderBuffer.h"

struct FSampleVolumeBuffer
{
    FSampleVolumeBuffer();
    
public:
    void BuildVolumeBuffer();
    
    void BuildRandomVolumeBuffer();
    
    void Update(XMFLOAT4* inBuffer);
    
    void* GetVolumeBuffer(){ return volumeBuffer.data(); }
    
protected:
    std::vector<fvector_4d> volumeBuffer;
};
