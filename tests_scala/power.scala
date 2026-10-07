import ifj26.*

/**
 * Integer power calculation
 * Author: Idris Hradecký
 *
 * @param base
 * @param exp
 */
def power(base: Int, exp: Int): Int =
    var result = 1
    var i = exp

    while i > 0 do
        result = result * base
        i = i - 1

    result

@main def main(): Unit =
    val res = power(2, 5)
    print(res)
    print("\n")
