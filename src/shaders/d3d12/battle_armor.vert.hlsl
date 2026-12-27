// GPU bone skinning plus what battle_armor.frag needs: the surface direction and the height on the body.
// Direct3D 12 only; the built .dxil files next to it are committed (see src/CMakeLists.txt).
#ifdef MU_D3D12_RAW_STORAGE_BUFFER
ByteAddressBuffer boneRows : register(t0, space0);
static const uint BoneRowSizeBytes = 16;
#else
StructuredBuffer<float4> boneRows : register(t0, space0);
#endif

cbuffer Skinning : register(b0, space1)
{
    float4x4 mvp;
    float4 bodyOriginAndScale;
    float4 boneScaleAndRestPoseScale;
    uint4 palette;
    float4 lightDirection;
    float4 fogParameters;
    uint4 textureCoordinateMode;
    float4 chromeParameters;
    float4 textureCoordinateParameters;
    float4 battleSettings; // x: time, y: crack cells, z: paint
};

struct VSInput
{
    float3 pos : TEXCOORD0;
    float3 normal : TEXCOORD1;
    float2 uv : TEXCOORD2;
    float4 color : TEXCOORD3;
    int positionBoneIndex : TEXCOORD4;
    int normalBoneIndex : TEXCOORD5;
};

struct VSOutput
{
    float4 pos : SV_Position;
    float2 uv : TEXCOORD0;
    float4 color : TEXCOORD1;
    float fogFactor : TEXCOORD2;
    float3 normal : TEXCOORD3;
    float3 viewAxis : TEXCOORD4;
    float height : TEXCOORD5;
    float3 timeCracksPaint : TEXCOORD6;
    float clipDist : SV_ClipDistance0;
};

#ifdef MU_D3D12_RAW_STORAGE_BUFFER
float4 loadBoneRow(uint row)
{
    return asfloat(boneRows.Load4(row * BoneRowSizeBytes));
}
#endif

float3 transformPosition(float3 position, int boneIndex)
{
    if (boneIndex < 0 || boneIndex >= int(palette.y))
    {
        return position;
    }

    const uint row = palette.x + uint(boneIndex) * 3;
#ifdef MU_D3D12_RAW_STORAGE_BUFFER
    const float4 row0 = loadBoneRow(row);
    const float4 row1 = loadBoneRow(row + 1);
    const float4 row2 = loadBoneRow(row + 2);
#else
    const float4 row0 = boneRows[row];
    const float4 row1 = boneRows[row + 1];
    const float4 row2 = boneRows[row + 2];
#endif
    float3 transformed;

    if (boneScaleAndRestPoseScale.x == 1.0)
    {
        const float restScale = boneScaleAndRestPoseScale.y != 0.0 ? boneScaleAndRestPoseScale.y : 1.0;
        const float4 restPosition = float4(position * restScale, 1.0);
        transformed = float3(dot(row0, restPosition), dot(row1, restPosition), dot(row2, restPosition));
    }
    else
    {
        transformed = float3(dot(row0.xyz, position), dot(row1.xyz, position), dot(row2.xyz, position));
        transformed = transformed * boneScaleAndRestPoseScale.x + float3(row0.w, row1.w, row2.w);
    }

    if (palette.z != 0)
    {
        transformed = bodyOriginAndScale.xyz + transformed * bodyOriginAndScale.w;
    }
    return transformed;
}
float3 transformNormal(float3 normal, int boneIndex)
{
    if (boneIndex < 0 || boneIndex >= int(palette.y))
    {
        return normal;
    }

    const uint row = palette.x + uint(boneIndex) * 3;
#ifdef MU_D3D12_RAW_STORAGE_BUFFER
    return float3(dot(loadBoneRow(row).xyz, normal),
                  dot(loadBoneRow(row + 1).xyz, normal),
                  dot(loadBoneRow(row + 2).xyz, normal));
#else
    return float3(dot(boneRows[row].xyz, normal),
                  dot(boneRows[row + 1].xyz, normal),
                  dot(boneRows[row + 2].xyz, normal));
#endif
}

VSOutput main(VSInput input)
{
    VSOutput output;
    float3 skinnedPosition = transformPosition(input.pos, input.positionBoneIndex);
    const float3 skinnedNormal = transformNormal(input.normal, input.normalBoneIndex);
    output.pos = mul(mvp, float4(skinnedPosition, 1.0));
    output.uv = input.uv;
    output.color = input.color;

    if (palette.w != 0)
    {
        const float luminosity = max(dot(skinnedNormal, lightDirection.xyz) * 0.8 + 0.4, 0.2);
        output.color.rgb = saturate(output.color.rgb * luminosity);
    }

    output.normal = skinnedNormal;
    // The row of the projection that gives the depth is the direction the camera looks in.
    output.viewAxis = mvp[3].xyz;
    output.height = palette.z != 0 ? skinnedPosition.z - bodyOriginAndScale.z : skinnedPosition.z;
    output.timeCracksPaint = battleSettings.xyz;

    output.clipDist = output.pos.w - 1.0;
    const float range = fogParameters.y - fogParameters.x;
    output.fogFactor = range > 0.001
        ? saturate((fogParameters.y - abs(output.pos.w)) / range)
        : 1.0;
    return output;
}
