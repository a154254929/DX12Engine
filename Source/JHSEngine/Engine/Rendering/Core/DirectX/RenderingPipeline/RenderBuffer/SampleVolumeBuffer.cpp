#include "SampleVolumeBuffer.h"

FSampleVolumeBuffer::FSampleVolumeBuffer()
{
    BuildVolumeBuffer();
}

void FSampleVolumeBuffer::BuildVolumeBuffer()
{
    volumeBuffer.clear();
    
    
    //八个角
    volumeBuffer.push_back(fvector_4d(1.0f, 1.0f, 1.0f, 0.0f));
    volumeBuffer.push_back(fvector_4d(-1.0f, -1.0f, -1.0f, 0.0f));
    
    volumeBuffer.push_back(fvector_4d(-1.0f, 1.0f, 1.0f, 0.0f));
    volumeBuffer.push_back(fvector_4d(1.0f, -1.0f, -1.0f, 0.0f));
    
    volumeBuffer.push_back(fvector_4d(1.0f, 1.0f, -1.0f, 0.0f));
    volumeBuffer.push_back(fvector_4d(-1.0f, -1.0f, 1.0f, 0.0f));
    
    volumeBuffer.push_back(fvector_4d(-1.0f, 1.0f, -1.0f, 0.0f));
    volumeBuffer.push_back(fvector_4d(1.0f, -1.0f, 1.0f, 0.0f));
    
    //六个中心点
    volumeBuffer.push_back(fvector_4d(-1.0f, 0.0f, 0.0f, 0.0f));
    volumeBuffer.push_back(fvector_4d(1.0f, 0.0f, 0.0f, 0.0f));
    
    volumeBuffer.push_back(fvector_4d(0.0f, -1.0f, 0.0f, 0.0f));
    volumeBuffer.push_back(fvector_4d(0.0f, 1.0f, 0.0f, 0.0f));
    
    volumeBuffer.push_back(fvector_4d(0.0f, 0.0f, -1.0f, 0.0f));
    volumeBuffer.push_back(fvector_4d(0.0f, 0.0f, 1.0f, 0.0f));
}

void FSampleVolumeBuffer::BuildRandomVolumeBuffer()
{
    if (volumeBuffer.size() == 0)
    {
        BuildVolumeBuffer();
    }
    
    for (auto& tmp : volumeBuffer)
    {
        float len = get_float_random_in_range(0.24, 1.0f);
        tmp.normalize();
        tmp *= len;
    }
}

void FSampleVolumeBuffer::Update(XMFLOAT4* inBuffer)
{
    memcpy(inBuffer, GetVolumeBuffer(), volumeBuffer.size() * sizeof(fvector_4d));
}
