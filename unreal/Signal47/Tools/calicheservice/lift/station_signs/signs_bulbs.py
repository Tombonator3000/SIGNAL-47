"""The arrow's bulbs in its own x, z: six down the tail, five round the head. Third value: 0 or 1, the two chase groups
(M_SignBulbA and M_SignBulbB). The painter and the geometry both read this."""
PLACES = [(0.72 - 0.17 * i, 0.0, i % 2) for i in range(6)] + [(-0.36, 0.165, 0), (-0.36, -0.165, 0), (-0.53, 0.085, 1), (-0.53, -0.085, 1), (-0.70, 0.0, 0)]
