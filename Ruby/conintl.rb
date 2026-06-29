require 'sinatra'


set :port, 8002


def numero_a_letras(n)
  return "cero" if n == 0
  
  unidades = ["", "uno", "dos", "tres", "cuatro", "cinco", "seis", "siete", "ocho", "nueve", "diez", 
              "once", "doce", "trece", "catorce", "quince", "dieciséis", "diecisiete", "dieciocho", "diecinueve"]
  decenas = ["", "", "veinte", "treinta", "cuarenta", "cincuenta", "sesenta", "setenta", "ochenta", "noventa"]
  centenas = ["", "ciento", "doscientos", "trescientos", "cuatrocientos", "quinientos", "seiscientos", "setecientos", "ochocientos", "novecientos"]

  return unidades[n] if n < 20
  return n == 20 ? "veinte" : "veinti" + unidades[n % 20] if n < 30
  return decenas[n / 10] + (n % 10 != 0 ? " y " + unidades[n % 10] : "") if n < 100
  return "cien" if n == 100
  return centenas[n / 100] + (n % 100 != 0 ? " " + numero_a_letras(n % 100) : "") if n < 1000
  return "mil" + (n % 1000 != 0 ? " " + numero_a_letras(n % 1000) : "") if n == 1000
  
  if n < 1000000
    prefijo_mil = n / 1000 == 1 ? "" : numero_a_letras(n / 1000) + " "
    return prefijo_mil + "mil" + (n % 1000 != 0 ? " " + numero_a_letras(n % 1000) : "")
  end

  "Número fuera de rango"
end


get '/conintl.rb' do

  numero_entero = (params['n'] || 10).to_i

  
  content_type 'text/plain; charset=utf-8'
  

  numero_a_letras(numero_entero)
end