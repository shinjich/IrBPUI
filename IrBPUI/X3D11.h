#pragma once
#ifndef _X3D11_H_
#define _X3D11_H_

#include <windows.h>
#include <d3d11_4.h>
#include <d3dcompiler.h>
#include <directxmath.h>

using namespace DirectX;
#if _UWP
using namespace Windows::UI::Core;
#endif

typedef struct {
	XMFLOAT3 Pos;
	XMFLOAT3 Tex;
} SimpleVertex;

typedef struct {
	XMMATRIX mView;
} CBNeverChanges;

typedef struct {
	XMMATRIX mProjection;
} CBChangeOnResize;

typedef struct {
	XMMATRIX mWorld;
} CBChangesEveryFrame;

typedef struct {
	ID3D11Texture2D* pTexture2D;
	ID3D11ShaderResourceView* pShaderResourceView;
	UINT uPitch;
} X3D11Texture;

class X3D11
{
private:
	ID3D11Device* m_pd3dDevice = nullptr;
	ID3D11DeviceContext* m_pImmediateContext = nullptr;
	IDXGISwapChain* m_pSwapChain = nullptr;
	ID3D11RenderTargetView* m_pRenderTargetView = nullptr;
	ID3D11Texture2D* m_pDepthStencil = nullptr;
	ID3D11DepthStencilView* m_pDepthStencilView = nullptr;
	ID3D11VertexShader* m_pVertexShader = nullptr;
	ID3D11InputLayout* m_pVertexLayout = nullptr;
	ID3D11PixelShader* m_pPixelShader = nullptr;
	ID3D11PixelShader* m_pPixelShaderForLine = nullptr;
	ID3D11Buffer* m_pCBNeverChanges = nullptr;
	ID3D11Buffer* m_pCBChangeOnResize = nullptr;
	ID3D11Buffer* m_pCBChangesEveryFrame = nullptr;
	ID3D11SamplerState* m_pSamplerLinear = nullptr;
	ID3D11RasterizerState* m_pRS = nullptr;
	ID3D11BlendState* m_pBlendState = nullptr;
	IDXGIAdapter* m_pAdapter = nullptr;
	X3D11Texture* m_pX3D11Texture = nullptr;
	int m_iNumOfTextures = 0;

#if _UWP
	HRESULT InitDevice( CoreWindow^ hWnd, int iNumOfTextures, UINT uWidth, UINT uHeight );
#else
	HRESULT InitDevice( HWND hWnd, int iNumOfTextures, UINT uWidth, UINT uHeight );
#endif
	void CleanupDevice();

protected:
	HRESULT CompileShader( LPVOID szFileNameOrText, LPCSTR szEntryPoint, LPCSTR szShaderModel, ID3DBlob** ppBlobOut );

public:
	X3D11(){};
	~X3D11(){ Destroy(); }

#if _UWP
	HRESULT Create( CoreWindow^ hWnd, UINT uMaxTextures, UINT uWidth, UINT uHeight );
#else
	HRESULT Create( HWND hWnd, UINT uMaxTextures, UINT uWidth, UINT uHeight );
#endif
	void Destroy();

	void Begin();
	void End( UINT uInterval );

	HRESULT CreateConstantBuffer( ID3D11Buffer** ppID3D11Buffer, UINT uSize );
	HRESULT CreateDynamicBuffer( ID3D11Buffer** ppID3D11Buffer, LPVOID pBits, UINT uSize );
	void SetDynamicBuffer( ID3D11Buffer* pID3D11Buffer, LPVOID pBits, UINT uSize );
	void ReleaseBuffer( ID3D11Buffer* pID3D11Buffer );

	HRESULT CreateTexture( int iTextureIndex, UINT uTextureWidth, UINT uTextureHeight );
	void SetTexture( int iTextureIndex, LPVOID pTextureBits );
	inline LPVOID Lock( ID3D11Buffer* pVertexBuffer );
	inline void Unlock( ID3D11Buffer* pVertexBuffer );

	void EnableAlpha( bool bEnable );
	void EnableDepth( bool bEnable );

	void DrawStrip( ID3D11Buffer* pVertexBuffer, UINT uNumOfVertices, UINT uVerticesOffset = 0, int iTextureIndex = -1 );
	void DrawLineStrip( ID3D11Buffer* pVertexBuffer, UINT uNumOfVertices, UINT uVerticesOffset = 0 );
};

#endif
