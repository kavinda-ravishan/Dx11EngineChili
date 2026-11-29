Texture2D tex;
SamplerState splr;

static const int max_radius = 15;
cbuffer Kernel
{
    uint n_taps;
    float4 coefficients[(max_radius * 2) + 1];
}

cbuffer Control
{
    bool horizontal;
}

float4 main(float2 uv : Texcoord) : SV_Target
{
    uint width, height;
    tex.GetDimensions(width, height);
    
    float dx, dy;
    if (horizontal)
    {
        dx = 1.0f / width;
        dy = 0.0f;
    }
    else
    {
        dx = 0.0f;
        dy = 1.0f / height;
    }
    const int r = n_taps / 2;
    
    float acc_alpha = 0.0f;
    float3 max_color = float3(0.0f, 0.0f, 0.0f);
    for (int i = -r; i <= r; i++)
    {
        const float2 tc = uv + float2(dx * i, dy * i);
        const float4 s = tex.Sample(splr, tc).rgba;
        const float coef = coefficients[i + r];
        acc_alpha += s.a * coef;
        max_color = max(s.rgb, max_color);
    }
    return float4(max_color, acc_alpha);
}