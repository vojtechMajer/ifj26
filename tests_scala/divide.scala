/**
  * Author: Vojtěch Majer
  * test algorithm
  */

import ifj26.*

@main def main(): Unit = 
    val res = divide(10, 3)
    print(res)
    print("\n")

/**
  * Whole number division
  *
  * @param divided
  * @param divider
  * @return
  */
def divide(dividend: Int, Divisor: Int): Int = 
    var a: Int = dividend
    var steps: Int = 0
    
    // Super fancy stuff
    while a > 0 do
        a = a-divider
        steps = steps + 1
    if a != 0 then
        steps = steps-1
    steps