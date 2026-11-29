// URL do aplicativo publicado no Google.
const url = "TODO Código oriundo do Script do Apps Script no Google Planilhas";

// Temperatura recebida por MQTT.
const texto = String(msg.payload).trim();
const temperatura = Number(texto);

// Interrompe o envio de valores inválidos.
if (texto === "" || !Number.isFinite(temperatura)) {
    node.warn("Temperatura invalida");
    return null;
}

// Acrescenta a temperatura à URL.
msg.url = url + "?temperatura=" + temperatura;

return msg;
