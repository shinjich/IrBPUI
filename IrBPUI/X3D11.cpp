// Original Author: Shinji Chiba (MSKK)
#include "X3D11.h"

HRESULT X3D11::CompileShader( LPVOID szFileNameOrText, LPCSTR szEntryPoint, LPCSTR szShaderModel, ID3DBlob** ppBlobOut )
{
	HRESULT hr = S_OK;

	assert( szFileNameOrText );
	assert( szEntryPoint );
	assert( szShaderModel );
	assert( ppBlobOut );

	UINT uShaderFlags = D3DCOMPILE_ENABLE_STRICTNESS;
#if defined( DEBUG ) || defined( _DEBUG )
	uShaderFlags |= D3DCOMPILE_DEBUG;
#endif

	ID3DBlob* pErrorBlob = nullptr;
	hr = D3DCompile( (LPCSTR) szFileNameOrText, strlen( (LPCSTR) szFileNameOrText ), nullptr, nullptr, nullptr, szEntryPoint, szShaderModel, uShaderFlags, 0, ppBlobOut, &pErrorBlob );
	if ( pErrorBlob )
		pErrorBlob->Release();

	return hr;
}

HRESULT X3D11::CreateTexture( int iTextureIndex, UINT uTextureWidth, UINT uTextureHeight )
{
	assert( iTextureIndex < m_iNumOfTextures );

	D3D11_TEXTURE2D_DESC desc = { 0, };
	desc.Width = uTextureWidth;
	desc.Height = uTextureHeight;
	desc.MipLevels = 1;
	desc.ArraySize = 1;
	desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
	desc.SampleDesc.Count = 1;
	desc.Usage = D3D11_USAGE_DYNAMIC;
	desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

	HRESULT hr = m_pd3dDevice->CreateTexture2D( &desc, nullptr, &m_pX3D11Texture[iTextureIndex].pTexture2D );
	if ( SUCCEEDED( hr ) )
	{
		D3D11_SHADER_RESOURCE_VIEW_DESC srvDesc = { 0, };
		srvDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
		srvDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
		srvDesc.Texture2D.MipLevels = 1;
		hr = m_pd3dDevice->CreateShaderResourceView( m_pX3D11Texture[iTextureIndex].pTexture2D, &srvDesc, &m_pX3D11Texture[iTextureIndex].pShaderResourceView );
		if ( SUCCEEDED( hr ) )
			m_pX3D11Texture[iTextureIndex].uPitch = uTextureWidth * sizeof(DWORD);
	}
	return hr;
}

#if _UWP
HRESULT X3D11::InitDevice( CoreWindow^ hWnd, int iNumOfTextures, UINT uWidth, UINT uHeight )
#else
HRESULT X3D11::InitDevice( HWND hWnd, int iNumOfTextures, UINT uWidth, UINT uHeight )
#endif
{
	HRESULT hr = S_OK;

	const D3D_DRIVER_TYPE driverTypes[] = {
		D3D_DRIVER_TYPE_HARDWARE,
		D3D_DRIVER_TYPE_WARP,
		D3D_DRIVER_TYPE_REFERENCE,
	};
	UINT numDriverTypes = ARRAYSIZE( driverTypes );

	const D3D_FEATURE_LEVEL featureLevels[] = {
		D3D_FEATURE_LEVEL_12_1,
		D3D_FEATURE_LEVEL_12_0,
		D3D_FEATURE_LEVEL_11_1,
		D3D_FEATURE_LEVEL_11_0,
	};
	UINT numFeatureLevels = ARRAYSIZE( featureLevels );

	for( UINT driverTypeIndex = 0; driverTypeIndex < numDriverTypes; driverTypeIndex++ )
	{
		D3D_DRIVER_TYPE driverType = driverTypes[driverTypeIndex];
		D3D_FEATURE_LEVEL featureLevel;
		hr = D3D11CreateDevice( nullptr, driverType, nullptr, 0, featureLevels, numFeatureLevels, D3D11_SDK_VERSION, &m_pd3dDevice, &featureLevel, &m_pImmediateContext );
		if ( hr == E_INVALIDARG )
			return hr;
		if( SUCCEEDED( hr ) )
			break;
	}
	if ( FAILED( hr ) )
		return hr;

	IDXGIFactory1* dxgiFactory = nullptr;
	IDXGIDevice* dxgiDevice = nullptr;
	hr = m_pd3dDevice->QueryInterface( __uuidof(IDXGIDevice), reinterpret_cast<void**>(&dxgiDevice) );
	if ( SUCCEEDED( hr ) )
	{
		hr = dxgiDevice->GetAdapter( &m_pAdapter );
		if ( SUCCEEDED(hr ) )
			hr = m_pAdapter->GetParent( __uuidof(IDXGIFactory1), reinterpret_cast<void**>(&dxgiFactory) );
		dxgiDevice->Release();
	}
	if ( FAILED( hr ) )
		return hr;

	IDXGIFactory2* dxgiFactory2 = nullptr;
	hr = dxgiFactory->QueryInterface( __uuidof(IDXGIFactory2), reinterpret_cast<void**>(&dxgiFactory2) );
	if ( dxgiFactory2 )
	{
		// DirectX 11.1~
		DXGI_SWAP_CHAIN_DESC1 sd = { 0, };
		sd.Width = uWidth;
		sd.Height = uHeight;
		sd.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
		sd.SampleDesc.Count = 1;
		sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		sd.BufferCount = 1;

		IDXGISwapChain1* pSwapChain1 = nullptr;
		hr = dxgiFactory2->CreateSwapChainForHwnd( m_pd3dDevice, hWnd, &sd, nullptr, nullptr, &pSwapChain1 );
		if ( SUCCEEDED( hr ) )
		{
			hr = pSwapChain1->QueryInterface( __uuidof(IDXGISwapChain), reinterpret_cast<void**>(&m_pSwapChain) );
			pSwapChain1->Release();
		}
		dxgiFactory2->Release();
	}
	else
	{
		// DirectX 11.0
		DXGI_SWAP_CHAIN_DESC sd = { 0, };
		sd.BufferCount = 1;
		sd.BufferDesc.Width = uWidth;
		sd.BufferDesc.Height = uHeight;
		sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
		sd.BufferDesc.RefreshRate.Numerator = 60;
		sd.BufferDesc.RefreshRate.Denominator = 1;
		sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		sd.OutputWindow = hWnd;
		sd.SampleDesc.Count = 1;
		sd.Windowed = TRUE;

		hr = dxgiFactory->CreateSwapChain( m_pd3dDevice, &sd, &m_pSwapChain );
	}

	dxgiFactory->MakeWindowAssociation( hWnd, DXGI_MWA_NO_WINDOW_CHANGES | DXGI_MWA_NO_ALT_ENTER );
	dxgiFactory->Release();

	if ( FAILED( hr ) )
		return hr;

	ID3D11Texture2D* pBackBuffer = nullptr;
	hr = m_pSwapChain->GetBuffer( 0, __uuidof( ID3D11Texture2D ), reinterpret_cast<void**>( &pBackBuffer ) );
	if ( FAILED( hr ) )
		return hr;
	hr = m_pd3dDevice->CreateRenderTargetView( pBackBuffer, nullptr, &m_pRenderTargetView );
	pBackBuffer->Release();
	if ( FAILED( hr ) )
		return hr;

	D3D11_TEXTURE2D_DESC descDepth = { 0, };
	descDepth.Width = uWidth;
	descDepth.Height = uHeight;
	descDepth.MipLevels = 1;
	descDepth.ArraySize = 1;
	descDepth.Format = DXGI_FORMAT_D16_UNORM;
	descDepth.SampleDesc.Count = 1;
	descDepth.BindFlags = D3D11_BIND_DEPTH_STENCIL;
	hr = m_pd3dDevice->CreateTexture2D( &descDepth, nullptr, &m_pDepthStencil );
	if ( FAILED( hr ) )
		return hr;
	D3D11_DEPTH_STENCIL_VIEW_DESC descDSV = { 0, };
	descDSV.Format = descDepth.Format;
	descDSV.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
	hr = m_pd3dDevice->CreateDepthStencilView( m_pDepthStencil, &descDSV, &m_pDepthStencilView );
	if ( FAILED( hr ) )
		return hr;
	m_pImmediateContext->OMSetRenderTargets( 1, &m_pRenderTargetView, m_pDepthStencilView );

	D3D11_VIEWPORT vp = { 0, 0, (FLOAT) uWidth, (FLOAT) uHeight, 0.0f, 1.0f };
	m_pImmediateContext->RSSetViewports( 1, &vp );

	const char szShader[] = {
		"Texture2D txDiffuse : register(t0);\n"
		"SamplerState samLinear : register(s0);\n"
		"cbuffer cbNeverChanges : register(b0) {\n"
		"	matrix View;\n"
		"};\n"
		"cbuffer cbChangeOnResize : register(b1) {\n"
		"	matrix Projection;\n"
		"};\n"
		"cbuffer cbChangesEveryFrame : register(b2) {\n"
		"	matrix World;\n"
		"};\n"
		"struct VS_INPUT {\n"
		"	float4 Pos : POSITION;\n"
		"	float3 Tex : TEXCOORD0;\n"
		"};\n"
		"struct PS_INPUT {\n"
		"	float4 Pos : SV_POSITION;\n"
		"	float3 Tex : TEXCOORD0;\n"
		"};\n"
		"PS_INPUT VS(VS_INPUT input) {\n"
		"	PS_INPUT output;\n"
		"	output.Pos = mul(input.Pos, World);\n"
		"	output.Pos = mul(output.Pos, View);\n"
		"	output.Pos = mul(output.Pos, Projection);\n"
		"	output.Tex = input.Tex;\n"
		"	return output;\n"
		"}\n"
		"float4 PS(PS_INPUT input) : SV_Target {\n"
		"   return txDiffuse.Sample(samLinear, input.Tex);\n"
		"}\n"
		"float4 PSLINE(PS_INPUT input) : SV_Target {\n"
		"   return float4(input.Tex, 1.0);\n"
		"}\n"
	};

	ID3DBlob* pVSBlob = nullptr;
	hr = CompileShader( (LPVOID) szShader, "VS", "vs_5_0", &pVSBlob );
	if ( FAILED( hr ) )
		return hr;
	hr = m_pd3dDevice->CreateVertexShader( pVSBlob->GetBufferPointer(), pVSBlob->GetBufferSize(), nullptr, &m_pVertexShader );
	if ( FAILED( hr ) )
	{    
		pVSBlob->Release();
		return hr;
	}
	D3D11_INPUT_ELEMENT_DESC layout[] = {
		{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
		{ "TEXCOORD", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
	};
	UINT numElements = ARRAYSIZE( layout );
	hr = m_pd3dDevice->CreateInputLayout( layout, numElements, pVSBlob->GetBufferPointer(), pVSBlob->GetBufferSize(), &m_pVertexLayout );
	pVSBlob->Release();
	if ( FAILED( hr ) )
		return hr;
	m_pImmediateContext->IASetInputLayout( m_pVertexLayout );

	ID3DBlob* pPSBlob = nullptr;
	hr = CompileShader( (LPVOID) szShader, "PS", "ps_5_0", &pPSBlob );
	if ( FAILED( hr ) )
		return hr;
	hr = m_pd3dDevice->CreatePixelShader( pPSBlob->GetBufferPointer(), pPSBlob->GetBufferSize(), nullptr, &m_pPixelShader );
	pPSBlob->Release();
	if ( FAILED( hr ) )
		return hr;
	hr = CompileShader( (LPVOID) szShader, "PSLINE", "ps_5_0", &pPSBlob );
	if ( FAILED( hr ) )
		return hr;
	hr = m_pd3dDevice->CreatePixelShader( pPSBlob->GetBufferPointer(), pPSBlob->GetBufferSize(), NULL, &m_pPixelShaderForLine );
	pPSBlob->Release();
	if ( FAILED( hr ) )
		return hr;

	m_pImmediateContext->IASetPrimitiveTopology( D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP );

	hr = CreateConstantBuffer( &m_pCBNeverChanges, sizeof(CBNeverChanges) );
	if ( FAILED( hr ) )
		return hr;
	hr = CreateConstantBuffer( &m_pCBChangeOnResize, sizeof(CBChangeOnResize) );
	if ( FAILED( hr ) )
		return hr;
	hr = CreateConstantBuffer( &m_pCBChangesEveryFrame, sizeof(CBChangesEveryFrame) );
	if ( FAILED( hr ) )
		return hr;

	m_pX3D11Texture = new X3D11Texture[iNumOfTextures];
	ZeroMemory( m_pX3D11Texture, iNumOfTextures * sizeof(X3D11Texture) );
	m_iNumOfTextures = iNumOfTextures;

	D3D11_RASTERIZER_DESC drd = { D3D11_FILL_SOLID, D3D11_CULL_FRONT, TRUE, 0, 0.0f, 0.0f, FALSE, FALSE, FALSE, FALSE };
	if ( m_pRS )
		m_pRS->Release();
	hr = m_pd3dDevice->CreateRasterizerState( &drd, &m_pRS );
	if ( SUCCEEDED( hr ) )
		m_pImmediateContext->RSSetState( m_pRS );

	D3D11_BLEND_DESC blendDesc = { 0, };
	blendDesc.RenderTarget[0].BlendEnable = TRUE;
	blendDesc.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
	blendDesc.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
	blendDesc.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
	blendDesc.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
	blendDesc.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
	blendDesc.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
	blendDesc.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
	const float blendFactor[4] = { D3D11_BLEND_ZERO, D3D11_BLEND_ZERO, D3D11_BLEND_ZERO, D3D11_BLEND_ZERO };
	m_pd3dDevice->CreateBlendState( &blendDesc, &m_pBlendState );
	m_pImmediateContext->OMSetBlendState( m_pBlendState, blendFactor, 0xffffffff );

	D3D11_SAMPLER_DESC sampDesc = { 0, };
	sampDesc.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
	sampDesc.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
	sampDesc.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
	sampDesc.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
	sampDesc.ComparisonFunc = D3D11_COMPARISON_NEVER;
	sampDesc.MaxLOD = D3D11_FLOAT32_MAX;
	hr = m_pd3dDevice->CreateSamplerState( &sampDesc, &m_pSamplerLinear );
	if ( FAILED( hr ) )
		return hr;

	XMMATRIX matview = XMMatrixIdentity();
	matview.r[3].m128_f32[2] = 2.414f;
	CBNeverChanges cb = { XMMatrixTranspose( matview ) };
	m_pImmediateContext->UpdateSubresource( m_pCBNeverChanges, 0, nullptr, &cb, 0, 0 );
	m_pImmediateContext->VSSetConstantBuffers( 0, 1, &m_pCBNeverChanges );

	XMMATRIX matProjection = XMMatrixPerspectiveFovLH( XM_PIDIV4, (FLOAT) uWidth / (FLOAT) uHeight, 0.01f, 100.0f );
	CBChangeOnResize cbChangesOnResize;
	cbChangesOnResize.mProjection = XMMatrixTranspose( matProjection );
	m_pImmediateContext->UpdateSubresource( m_pCBChangeOnResize, 0, nullptr, &cbChangesOnResize, 0, 0 );
	m_pImmediateContext->VSSetConstantBuffers( 1, 1, &m_pCBChangeOnResize );
	m_pImmediateContext->GSSetConstantBuffers( 1, 1, &m_pCBChangeOnResize );

	CBChangesEveryFrame cbc;
	cbc.mWorld = XMMatrixTranspose( XMMatrixIdentity() );
	m_pImmediateContext->UpdateSubresource( m_pCBChangesEveryFrame, 0, nullptr, &cbc, 0, 0 );

	return S_OK;
}

HRESULT X3D11::CreateConstantBuffer( ID3D11Buffer** ppID3D11Buffer, UINT uSize )
{
	D3D11_BUFFER_DESC bd;
	bd.ByteWidth = uSize;
	bd.Usage = D3D11_USAGE_DEFAULT;
	bd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	bd.CPUAccessFlags = 0;
	bd.MiscFlags = 0;
	bd.StructureByteStride = 0;
	return m_pd3dDevice->CreateBuffer( &bd, nullptr, ppID3D11Buffer );
}

HRESULT X3D11::CreateDynamicBuffer( ID3D11Buffer** ppID3D11Buffer, LPVOID pBits, UINT uSize )
{
	D3D11_BUFFER_DESC desc;
	desc.ByteWidth = uSize;
	desc.Usage = D3D11_USAGE_DYNAMIC;
	desc.BindFlags = D3D11_BIND_VERTEX_BUFFER;
	desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
	desc.MiscFlags = 0;
	desc.StructureByteStride = 0;

	HRESULT hr = m_pd3dDevice->CreateBuffer( &desc, nullptr, ppID3D11Buffer );
	if ( SUCCEEDED( hr ) )
	{
		D3D11_MAPPED_SUBRESOURCE msr;
		hr = m_pImmediateContext->Map( *ppID3D11Buffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &msr );
		if ( SUCCEEDED( hr ) )
		{
			if ( msr.pData )
				CopyMemory( msr.pData, pBits, uSize );
			m_pImmediateContext->Unmap( *ppID3D11Buffer, 0 );
		}
	}
	return hr;
}

void X3D11::SetDynamicBuffer( ID3D11Buffer* pID3D11Buffer, LPVOID pBits, UINT uSize )
{
	LPVOID p = Lock( pID3D11Buffer );
	if ( p )
	{
		CopyMemory( p, pBits, uSize );
		Unlock( pID3D11Buffer );
	}
}

void X3D11::ReleaseBuffer( ID3D11Buffer* pID3D11Buffer )
{
	if ( pID3D11Buffer )
	{
		pID3D11Buffer->Release();
		pID3D11Buffer = nullptr;
	}
}

void X3D11::CleanupDevice()
{
	if ( m_pImmediateContext )
	{
		m_pImmediateContext->ClearState();
		m_pImmediateContext = nullptr;
	}
	if ( m_pX3D11Texture )
	{
		for( int iTextureIndex = 0; iTextureIndex < m_iNumOfTextures; iTextureIndex++ )
		{
			if ( m_pX3D11Texture[iTextureIndex].pShaderResourceView )
			{
				m_pX3D11Texture[iTextureIndex].pShaderResourceView->Release();
				m_pX3D11Texture[iTextureIndex].pShaderResourceView = NULL;
			}
			if ( m_pX3D11Texture[iTextureIndex].pTexture2D )
			{
				m_pX3D11Texture[iTextureIndex].pTexture2D->Release();
				m_pX3D11Texture[iTextureIndex].pTexture2D = NULL;
			}
			m_pX3D11Texture[iTextureIndex].uPitch = 0;
		}
		delete [] m_pX3D11Texture;
		m_pX3D11Texture = NULL;
		m_iNumOfTextures = 0;
	}

	if ( m_pBlendState )
	{
		m_pBlendState->Release();
		m_pBlendState = nullptr;
	}
	if ( m_pRS )
	{
		m_pRS->Release();
		m_pRS = nullptr;
	}

	if ( m_pSamplerLinear )
	{
		m_pSamplerLinear->Release();
		m_pSamplerLinear = nullptr;
	}

	if ( m_pCBNeverChanges )
	{
		m_pCBNeverChanges->Release();
		m_pCBNeverChanges = nullptr;
	}
	if ( m_pCBChangeOnResize )
	{
		m_pCBChangeOnResize->Release();
		m_pCBChangeOnResize = nullptr;
	}
	if ( m_pCBChangesEveryFrame )
	{
		m_pCBChangesEveryFrame->Release();
		m_pCBChangesEveryFrame = nullptr;
	}

	if ( m_pVertexLayout )
	{
		m_pVertexLayout->Release();
		m_pVertexLayout = nullptr;
	}
	if ( m_pVertexShader )
	{
		m_pVertexShader->Release();
		m_pVertexShader = nullptr;
	}
	if ( m_pPixelShader )
	{
		m_pPixelShader->Release();
		m_pPixelShader = nullptr;
	}
	if ( m_pDepthStencil )
	{
		m_pDepthStencil->Release();
		m_pDepthStencil = nullptr;
	}
	if ( m_pDepthStencilView )
	{
		m_pDepthStencilView->Release();
		m_pDepthStencilView = nullptr;
	}
	if ( m_pRenderTargetView )
	{
		m_pRenderTargetView->Release();
		m_pRenderTargetView = nullptr;
	}
	if ( m_pSwapChain )
	{
		m_pSwapChain->Release();
		m_pSwapChain = nullptr;
	}
	if ( m_pImmediateContext )
	{
		m_pImmediateContext->Release();
		m_pImmediateContext = nullptr;
	}
	if ( m_pAdapter )
	{
		m_pAdapter->Release();
		m_pAdapter = NULL;
	}
	if ( m_pd3dDevice )
	{
		m_pd3dDevice->Release();
		m_pd3dDevice = nullptr;
	}
}

#if _UWP
HRESULT X3D11::Create( CoreWindow^ hWnd, UINT uMaxTextures, UINT uWidth, UINT uHeight )
#else
HRESULT X3D11::Create( HWND hWnd, UINT uMaxTextures, UINT uWidth, UINT uHeight )
{
	if ( m_pAdapter )
	{
		m_pAdapter->Release();
		m_pAdapter = nullptr;
	}
	return InitDevice( hWnd, uMaxTextures, uWidth, uHeight );
}
#endif

void X3D11::Destroy()
{
	CleanupDevice();
}

void X3D11::Begin()
{
	const float csvColorBlack[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
	m_pImmediateContext->ClearRenderTargetView( m_pRenderTargetView, csvColorBlack );
	m_pImmediateContext->ClearDepthStencilView( m_pDepthStencilView, D3D11_CLEAR_DEPTH, 1.0f, 0 );
}

void X3D11::End( UINT uInterval )
{
	m_pSwapChain->Present( uInterval, 0 );
}

void X3D11::SetTexture( int iTextureIndex, LPVOID pTextureBits )
{
	D3D11_MAPPED_SUBRESOURCE msr;
	if ( SUCCEEDED( m_pImmediateContext->Map( m_pX3D11Texture[iTextureIndex].pTexture2D, 0, D3D11_MAP_WRITE_DISCARD, 0, &msr ) ) )
	{
		D3D11_TEXTURE2D_DESC desc;
		m_pX3D11Texture[iTextureIndex].pTexture2D->GetDesc( &desc );
		CopyMemory( msr.pData, pTextureBits, desc.Height * desc.Width * sizeof(DWORD) );
		m_pImmediateContext->Unmap( m_pX3D11Texture[iTextureIndex].pTexture2D, 0 );
	}
}

inline LPVOID X3D11::Lock( ID3D11Buffer* pVertexBuffer )
{
	D3D11_MAPPED_SUBRESOURCE msr;
	if ( SUCCEEDED( m_pImmediateContext->Map( pVertexBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &msr ) ) )
		return msr.pData;
	return NULL;
}

inline void X3D11::Unlock( ID3D11Buffer* pVertexBuffer )
{
	m_pImmediateContext->Unmap( pVertexBuffer, 0 );
}

void X3D11::DrawStrip( ID3D11Buffer* pVertexBuffer, UINT uNumOfVertices, UINT uVerticesOffset, int iTextureIndex )
{
	const UINT uStride = sizeof(SimpleVertex);
	const UINT uOffset = 0;
	m_pImmediateContext->IASetVertexBuffers( 0, 1, &pVertexBuffer, &uStride, &uOffset );
	m_pImmediateContext->IASetPrimitiveTopology( D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP );
	m_pImmediateContext->VSSetShader( m_pVertexShader, nullptr, 0 );
	m_pImmediateContext->VSSetConstantBuffers( 2, 1, &m_pCBChangesEveryFrame );
	m_pImmediateContext->PSSetConstantBuffers( 2, 1, &m_pCBChangesEveryFrame );
	if ( iTextureIndex >= 0 )
	{
		m_pImmediateContext->PSSetShaderResources( 0, 1, &m_pX3D11Texture[iTextureIndex].pShaderResourceView );
		m_pImmediateContext->PSSetSamplers( 0, 1, &m_pSamplerLinear );
		m_pImmediateContext->PSSetShader( m_pPixelShader, nullptr, 0 );
	}
	else
		m_pImmediateContext->PSSetShader( m_pPixelShaderForLine, nullptr, 0 );
	m_pImmediateContext->Draw( uNumOfVertices, uVerticesOffset );
}

void X3D11::DrawLineStrip( ID3D11Buffer* pVertexBuffer, UINT uNumOfVertices, UINT uVerticesOffset )
{
	const UINT uStride = sizeof(SimpleVertex);
	const UINT uOffset = 0;
	m_pImmediateContext->IASetVertexBuffers( 0, 1, &pVertexBuffer, &uStride, &uOffset );
	m_pImmediateContext->IASetPrimitiveTopology( D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP );
	m_pImmediateContext->VSSetShader( m_pVertexShader, nullptr, 0 );
	m_pImmediateContext->VSSetConstantBuffers( 2, 1, &m_pCBChangesEveryFrame );
	m_pImmediateContext->PSSetShader( m_pPixelShaderForLine, nullptr, 0 );
	m_pImmediateContext->PSSetConstantBuffers( 2, 1, &m_pCBChangesEveryFrame );
	m_pImmediateContext->Draw( uNumOfVertices, uVerticesOffset );
}

void X3D11::EnableAlpha( bool bEnable )
{
	const float blendFactor[4] = { D3D11_BLEND_ZERO, D3D11_BLEND_ZERO, D3D11_BLEND_ZERO, D3D11_BLEND_ZERO };
	if ( bEnable )
		m_pImmediateContext->OMSetBlendState( m_pBlendState, blendFactor, 0xffffffff );
	else
		m_pImmediateContext->OMSetBlendState( nullptr, blendFactor, 0xffffffff );
}

void X3D11::EnableDepth( bool bEnable )
{
	if ( bEnable )
		m_pImmediateContext->OMSetRenderTargets( 1, &m_pRenderTargetView, m_pDepthStencilView );
	else
		m_pImmediateContext->OMSetRenderTargets( 1, &m_pRenderTargetView, nullptr );
}
