package ifj26

def readLine(): String =
  val sb = new StringBuilder
  var c = System.in.read()
  while c != -1 && c != '\n' do
    sb.append(c.toChar)
    c = System.in.read()
  if c == '\n' then
    sb.append('\n')
  sb.toString

def readBooleanMaybe(): Boolean | Unit =
  readLine().toLowerCase() match
    case "true" => true
    case "false" => false
    case _ => ()

def readBoolean(): Boolean =
  readLine().toLowerCase() match
    case "true" => true
    case _ => false

// Numeric readers consume the LF terminator, but must not trim input whitespace.
private def readNumberLine(): String = readLine().stripSuffix("\n")

def readIntMaybe(): Int | Unit =
  val line = readNumberLine()
  if line.matches("[+-]?[0-9]+") then line.toIntOption.getOrElse(())
  else ()

def readInt(): Int =
  readIntMaybe() match
    case value: Int => value
    case _ => 0

private val decimalDoublePattern =
  "[+-]?(?:(?:[0-9]+(?:\\.[0-9]*)?|\\.[0-9]+)(?:[eE][+-]?[0-9]+)?)"

def readDoubleMaybe(): Double | Unit =
  Option(readNumberLine())
    .filter(_.matches(decimalDoublePattern))
    .flatMap(_.toDoubleOption)
    .filter(_.isFinite)
    .getOrElse(())

def readDouble(): Double =
  readDoubleMaybe() match
    case value: Double => value
    case _ => 0.0

// C %a spelling: omit an empty fractional part and include the exponent sign.
private def hexDouble(value: Double): String =
  val negative = java.lang.Double.doubleToRawLongBits(value) < 0
  if value.isNaN then
    if negative then "-nan" else "nan"
  else if value.isInfinity then
    if negative then "-inf" else "inf"
  else
    val hex = java.lang.Double.toHexString(value)
    val exponentAt = hex.indexOf('p')
    val mantissa = hex.substring(0, exponentAt).stripSuffix(".0")
    val exponent = hex.substring(exponentAt + 1)
    mantissa + "p" + (if exponent.startsWith("-") then exponent else "+" + exponent)

private def fixedDouble(value: Double): String =
  // Construct from the actual binary value: decimal valueOf/Formatter can round
  // differently from C %.2f at halfway points. Keep the sign of rounded zero.
  val rounded = new java.math.BigDecimal(value).setScale(2, java.math.RoundingMode.HALF_EVEN)
  val sign = if value < 0 && rounded.signum() == 0 then "-" else ""
  sign + rounded.toPlainString

def toStr(value: Any): String = value match
  case number: Double if number.isFinite && number % 1.0 != 0.0 => fixedDouble(number)
  case number: Double => hexDouble(number)
  case values: List[?] => values.iterator.map(toStr).mkString("List(", ", ", ")")
  case _ => value.toString

def print(value: Any): Unit =
  val text = value match
    case number: Double => hexDouble(number)
    case _ => toStr(value)
  scala.Console.print(text)

def toInt(value: Double): Int = value.toInt

def strLength(value: String): Int = value.length

def subStr(value: String, start: Int, end: Int): String =
  if start < 0 || end < 0 || start > end || start >= value.length || end > value.length then
    scala.sys.exit(40)
  value.substring(start, end)

def ord(value: String, index: Int): Int =
  if index < 0 || index >= value.length then -1
  else value.charAt(index).toInt

def chr(code: Int): String =
  if code < 0 || code > 127 then scala.sys.exit(58)
  code.toChar.toString
