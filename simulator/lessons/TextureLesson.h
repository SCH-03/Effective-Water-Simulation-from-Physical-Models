#pragma once
#include <d3d11.h>
#include <DirectXMath.h>
#include <wrl/client.h>
#include <filesystem>
#include <cstddef>

// 첫 수업의 position 12바이트 뒤에 UV 8바이트가 붙었다.
struct TextureLessonVertex
{
    DirectX::XMFLOAT3 position;
    DirectX::XMFLOAT2 uv;
};

static_assert(sizeof(TextureLessonVertex) == 20 && offsetof(TextureLessonVertex, uv) == 12);

// 행렬 64 + 스크롤 16 + 카메라 16 = 96바이트. HLSL과 순서를 맞춘다.
struct TextureLessonFrame
{
    DirectX::XMFLOAT4X4 viewProjection;
    DirectX::XMFLOAT4 scrollTimeSpeedTiling; // 시간, U속도, V속도, 반복 수
    DirectX::XMFLOAT4 cameraPositionAndLayers;
};

static_assert(sizeof(TextureLessonFrame) == 96 && offsetof(TextureLessonFrame, scrollTimeSpeedTiling) == 64);
static_assert(offsetof(TextureLessonFrame, cameraPositionAndLayers) == 80);

enum class LessonLighting
{
    Diffuse,
    Specular,
    Fresnel
};

// TextureFrame의 마지막 성분으로 PS에도 같은 값을 전달한다.
enum class LessonSurface
{
    SingleLayer = 0,
    LayeredPlane = 1,
    Gerstner = 2
};

class TextureLesson
{
  public:
    void Initialize(ID3D11Device* device, ID3D11DeviceContext* context, const std::filesystem::path& shaders,
                    const std::filesystem::path& image);
    void ReloadShaders(ID3D11Device* device, const std::filesystem::path& shaders);
    void Draw(ID3D11DeviceContext* context, const DirectX::XMFLOAT4X4& viewProjection,
              const DirectX::XMFLOAT3& cameraPosition, bool wireframe, bool showUV, bool scrolling = false,
              float timeSeconds = 0, bool bumpMapping = false, unsigned bumpDisplay = 0,
              LessonLighting lighting = LessonLighting::Diffuse,
              LessonSurface surface = LessonSurface::SingleLayer);

  private:
    Microsoft::WRL::ComPtr<ID3D11Buffer> vertices_, indices_, frame_;
    Microsoft::WRL::ComPtr<ID3D11Buffer> gridVertices_, gridIndices_;
    UINT gridIndexCount_ = 0;
    Microsoft::WRL::ComPtr<ID3D11VertexShader> waveVS_;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> waveLayout_;
    Microsoft::WRL::ComPtr<ID3D11VertexShader> vs_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> texturePS_, uvPS_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> scrollPS_, scrollUVPS_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> bumpPS_, bumpHeightPS_, bumpNormalPS_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> specularPS_;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> fresnelPS_, reflectancePS_;
    Microsoft::WRL::ComPtr<ID3D11InputLayout> layout_;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> image_;
    Microsoft::WRL::ComPtr<ID3D11SamplerState> sampler_;
    Microsoft::WRL::ComPtr<ID3D11RasterizerState> solid_, wire_;
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> depth_;
    Microsoft::WRL::ComPtr<ID3D11BlendState> blend_;
};
