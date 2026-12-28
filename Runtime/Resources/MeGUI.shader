Shader "Hidden/MeGUI"
{
    Properties { _MainTex ("", 2D) = "white" {} }
    SubShader
    {
        Cull Off ZWrite Off ZTest Always
        Pass // 0: shapes
        {
            Blend One OneMinusSrcAlpha
            HLSLPROGRAM
            #pragma vertex vert
            #pragma fragment frag
            #include "MeGUIDraw.hlsl"
            ENDHLSL
        }
        Pass // 1: blur and bloom
        {
            Blend Off
            HLSLPROGRAM
            #pragma vertex vert
            #pragma fragment frag
            #include "MeGUIPostPass.hlsl"
            ENDHLSL
        }
        Pass // 2: added
        {
            Blend One One
            HLSLPROGRAM
            #pragma vertex vert
            #pragma fragment frag
            #include "MeGUIPostPass.hlsl"
            ENDHLSL
        }
        Pass // 3: like light on a screen
        {
            Blend One OneMinusSrcColor, Zero One
            HLSLPROGRAM
            #pragma vertex vert
            #pragma fragment frag
            #include "MeGUIPostPass.hlsl"
            ENDHLSL
        }
        Pass // 4: what the camera saw
        {
            Blend Off
            HLSLPROGRAM
            #pragma vertex vert
            #pragma fragment copy
            #include "MeGUIPostPass.hlsl"
            ENDHLSL
        }
        Pass // 5: onto the screen
        {
            Blend Off
            HLSLPROGRAM
            #pragma vertex vert
            #pragma fragment frag
            #pragma target 4.5
            #include "UnityCG.cginc"
            sampler2D _MainTex;
            int _MeGUILinear, _MeGUIClear;
            struct V2P { float4 pos : SV_POSITION; float2 uv : TEXCOORD0; };
            V2P vert(appdata_img i) { V2P o; o.pos = UnityObjectToClipPos(i.vertex); o.uv = i.texcoord; return o; }
            float4 frag(V2P i) : SV_Target
            {
                float4 c = tex2D(_MainTex, i.uv);
                if (_MeGUIClear && c.a > 0) c.rgb /= c.a; // the colors are multiplied with it, and that has to be so in the space of the target
                if (_MeGUILinear) c.rgb = float3(GammaToLinearSpaceExact(c.r), GammaToLinearSpaceExact(c.g), GammaToLinearSpaceExact(c.b));
                return _MeGUIClear ? float4(c.rgb * c.a, c.a) : float4(c.rgb, 1);
            }
            ENDHLSL
        }
    }
}
