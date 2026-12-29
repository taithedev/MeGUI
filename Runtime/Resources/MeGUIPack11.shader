// Written by tools~/port.mjs.
Shader "Hidden/MeGUIPack11"
{
    SubShader
    {
        Cull Off ZWrite Off ZTest Always
        Pass
        {
            Blend One OneMinusSrcAlpha
            HLSLPROGRAM
            #pragma vertex vert
            #pragma fragment frag
            #define MEGUI_PACK 11
            #include "MeGUIDraw.hlsl"
            ENDHLSL
        }
    }
}
