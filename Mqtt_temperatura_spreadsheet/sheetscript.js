const PLANILHA_ID = "TODO_Adicionar ID da planilha";

function doGet(e) {
  try {
    // Recebe a temperatura enviada na URL.
    const texto = e.parameter.temperatura;

    if (texto === undefined || texto.trim() === "") {
      throw new Error("Temperatura ausente");
    }

    const temperatura = Number(texto);

    if (!Number.isFinite(temperatura)) {
      throw new Error("Temperatura invalida");
    }

    // Localiza a aba de armazenamento.
    const aba = SpreadsheetApp
      .openById(PLANILHA_ID)
      .getSheetByName("Dados");

    if (!aba) {
      throw new Error("Aba Dados nao encontrada");
    }

    // Grava data, hora e temperatura.
    aba.appendRow([new Date(), temperatura]);

    return ContentService.createTextOutput("OK");

  } catch (erro) {
    return ContentService.createTextOutput(
      "ERRO: " + erro.message
    );
  }
}
