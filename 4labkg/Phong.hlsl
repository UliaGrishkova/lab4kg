cbuffer cbPerObject : register(b0)
{
    float4x4 gWorld;
    float4x4 gWorldViewProj;
    float3 gEyePos;
    float gShininess;
    float3 gLightDir;
    float gAmbient;
    float3 gLightColor;
    float gSpecular;
};

struct VertexIn
{
    float3 PosL : POSITION;
    float3 NormalL : NORMAL;
    float4 Color : COLOR;
};

struct VertexOut
{
    float4 PosH : SV_POSITION;
    float3 PosW : POSITION;
    float3 NormalW : NORMAL;
    float4 Color : COLOR;
};

VertexOut VS(VertexIn vin)
{
    VertexOut vout;
    vout.PosW = mul(float4(vin.PosL, 1.0f), gWorld).xyz;
    vout.NormalW = mul(vin.NormalL, (float3x3) gWorld);
    vout.PosH = mul(float4(vin.PosL, 1.0f), gWorldViewProj);
    vout.Color = vin.Color;
    return vout;
}

float4 PS(VertexOut pin) : SV_Target
{
    float3 n = normalize(pin.NormalW);
    float3 l = normalize(-gLightDir);
    float3 v = normalize(gEyePos - pin.PosW);
    float3 r = reflect(-l, n);

    float ndotl = max(dot(n, l), 0.0f);

    float3 ambient = gAmbient * gLightColor;
    float3 diffuse = ndotl * gLightColor;

    float spec = 0.0f;
    if (ndotl > 0.0f)
        spec = pow(max(dot(r, v), 0.0f), gShininess);
    float3 specular = gSpecular * spec * gLightColor;

    float3 color = (ambient + diffuse) * pin.Color.rgb + specular;
    return float4(color, pin.Color.a);
}