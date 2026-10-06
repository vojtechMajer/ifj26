/**
  * Author: Jan Rojíček
  * test algorithm of babylonian method for finding square root
  */

import ifj26.*

@main def main(): Unit = 
  val root = square_root(9, 0.0001)
  print("square root of 9 is ")
  print(root)
  print("\n")

/**
  * aproximates square root of num till it satisfies chosen accuracy
  *
  * @param num
  * @param acc
  * @return Double
  */



def square_root(num : Double, acc : Double): Double =
  var res : Double = num 
  var last_res : Double = 0
  var diff : Double = 1;
  while diff > acc do
    last_res = res
    res = 0.5 * (last_res + num / last_res)
    if res > last_res then
      diff = res - last_res
    else
      diff = last_res - res
  res
  