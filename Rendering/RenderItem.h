#pragma once
#include "Core.h"
#include "../RHI/D3D12Driver.h"

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

struct Material
{
    bool HasAlbedo = false;
    std::shared_ptr<Texture> Albedo;
    bool HasNormal = false;
    std::shared_ptr<Texture> Normal;
    bool HasMetallicRoughness = false;
    std::shared_ptr<Texture> MetallicRoughness;
    bool IsTransparent = false;
    bool IsWater = false;
    bool IsTerrain = false;
    std::shared_ptr<Texture> Heightmap;
    float Opacity = 0.5f;
    bool CastShadows = true;
};

struct Vertex
{
    DirectX::XMFLOAT3 Position;
    DirectX::XMFLOAT2 UV;
    DirectX::XMFLOAT3 Normal;
    DirectX::XMFLOAT3 Tangent;
    DirectX::XMFLOAT3 Binormal;
};

struct LightVertex
{
    DirectX::XMFLOAT3 Position;
};

struct Primitive
{
    DirectX::XMFLOAT4X4 LocalPrimTransform; // Local Prim Transform, in Object Space
    std::shared_ptr<Buffer> m_vertexBuffer;
    std::shared_ptr<Buffer> m_indicesBuffer;
    int m_vertexCount;
    int m_indexCount;
};

class RenderItem
{
public:
    RenderItem();
    ~RenderItem();
    
    void ImportMesh(std::shared_ptr<D3D12Driver> device, std::string filePath);
    void ImportMesh(std::shared_ptr<D3D12Driver> device, const aiScene* scene, int materialIndex, const std::string& identifier);
    void CreateQuadMesh(std::shared_ptr<D3D12Driver> device);
    void CreateGridMesh(std::shared_ptr<D3D12Driver> device, DirectX::XMFLOAT2 dimensions, int subdivision);
    void SetPath(const std::string& filePath) { m_path = filePath; }

    std::string GetPath() { return m_path; }
    std::vector<Primitive>& GetPrimitives() { return m_primitives; }
    Material& GetMaterial() { return m_material; }
    std::string GetMeshIdentifier() { return m_path; }
    
private:
    void ProcessPrimitive(std::shared_ptr<D3D12Driver> device, aiMesh *mesh, const aiScene *scene);
    void ProcessNode(std::shared_ptr<D3D12Driver> device, aiNode *node, const aiScene *scene, int materialIndex = -1);

    std::string m_path;
    std::vector<Primitive> m_primitives;
    Material m_material;
    
    int m_instanceCount = 1;
};
