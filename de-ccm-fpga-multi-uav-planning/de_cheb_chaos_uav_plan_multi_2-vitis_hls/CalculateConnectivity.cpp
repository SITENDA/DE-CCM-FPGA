#include "CalculateConnectivity.h"

float CalculateConnectivity_HLS(
    IndividualPath &indPathLocId,
    unsigned int num_dimensions)
{
#pragma HLS INLINE off

    float conn_score = 0.0f;
    static const float inv_conn_lut[33] = {
        10.0f,   // c = 0
        1.0f,    // c = 1
        0.5f,
        0.3333f,
        0.25f,
        0.2f,
        0.1666f,
        0.1428f,
        0.125f,
        0.1111f,
        0.1f,
        0.0909f,
        0.0833f,
        0.0769f,
        0.0714f,
        0.0666f,
        0.0625f,
        0.0588f,
        0.0555f,
        0.0526f,
        0.05f,
        0.0476f,
        0.0454f,
        0.0434f,
        0.0416f,
        0.04f,
        0.0384f,
        0.0370f,
        0.0357f,
        0.0344f,
        0.0333f,
        0.0322f,
        0.03125f
    };

CONN_LOOP:
    for (int k = 0; k < MAX_DIMENSIONS; k++) {
#pragma HLS PIPELINE II=1

        if (k >= (int)num_dimensions)
            break;

        DimensionId d = (DimensionId)k;
        LocalId loc = indPathLocId[k];

        // --------------------------------------------------------
        // SINGLE BRAM READ (no reuse → fine for II=1)
        // --------------------------------------------------------
        ConnCount c = forward_conn_count[d][loc];

        // --------------------------------------------------------
        // Accumulate (NO extra arrays, NO reduction tree)
        // --------------------------------------------------------
        float contrib;

        contrib = inv_conn_lut[c];

        conn_score += contrib;
    }

    return conn_score;
}
