import ifj26.*

/**
  * Recursive countdown from n to 0
  * Author: Tomáš Koláček
  *
  * @param n
  */
def countdown(n: Int): Unit = 
    if n < 0 then
        print("n must be positive")
        return

    print(n)
    print("\n")
    if n == 0 then
        return
    countdown(n-1)

@main def main(): Unit =
    countdown(5)
