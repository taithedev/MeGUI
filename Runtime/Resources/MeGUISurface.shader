// The picture of a MeGUISurface, as bright as a screen: it needs no light. For the built-in and the Universal pipeline.
Shader "MeGUI/Surface"
{
    Properties
    {
        _MainTex ("Picture", 2D) = "black" {}
        _Brightness ("Brightness", Range(0, 4)) = 1
    }
    SubShader
    {
        Tags { "RenderType" = "Opaque" "Queue" = "Geometry" }
        Pass
        {
            HLSLPROGRAM
            #pragma vertex vert
            #pragma fragment frag
            #pragma multi_compile_fog
            #pragma multi_compile_instancing
            #include "UnityCG.cginc"
            sampler2D _MainTex;
            float _Brightness;
            struct V { float4 at : POSITION; float2 uv : TEXCOORD0; UNITY_VERTEX_INPUT_INSTANCE_ID };
            struct F { float4 at : SV_POSITION; float2 uv : TEXCOORD0; UNITY_FOG_COORDS(1) UNITY_VERTEX_OUTPUT_STEREO };
            F vert(V v)
            {
                F o;
                UNITY_SETUP_INSTANCE_ID(v); UNITY_INITIALIZE_OUTPUT(F, o); UNITY_INITIALIZE_VERTEX_OUTPUT_STEREO(o);
                o.at = UnityObjectToClipPos(v.at); o.uv = v.uv;
                UNITY_TRANSFER_FOG(o, o.at);
                return o;
            }
            float4 frag(F i) : SV_Target
            {
                float4 c = float4(tex2D(_MainTex, i.uv).rgb * _Brightness, 1);
                UNITY_APPLY_FOG(i.fogCoord, c);
                return c;
            }
            ENDHLSL
        }
    }
}
