function formateraBladstid(varde, tidszon, format) {
  if (varde === "" || varde === null || varde === undefined) return "";
  if (varde instanceof Date) return Utilities.formatDate(varde, tidszon, format);
  if (typeof varde === "string") {
    if (/^\d{4}-\d{2}-\d{2}T/.test(varde)) {
      return Utilities.formatDate(new Date(varde), tidszon, format);
    }
    if (/^(Sun|Mon|Tue|Wed|Thu|Fri|Sat)\s/.test(varde)) {
      if (format === "HH:mm:ss") {
        const time = varde.match(/\b\d{2}:\d{2}:\d{2}\b/);
        if (time) return time[0];
      }
      const parsed = new Date(varde);
      if (Number.isFinite(parsed.getTime())) {
        return Utilities.formatDate(parsed, tidszon, format);
      }
    }
    if (format === "HH:mm:ss") {
      const time = varde.match(/\b\d{2}:\d{2}:\d{2}\b/);
      if (time) return time[0];
    }
  }
  return String(varde);
}

function hittaHoppRad(sheet, id) {
  if (!id || sheet.getLastRow() < 2) return 0;
  const idRader = sheet.getRange(2, 10, sheet.getLastRow() - 1, 1).getValues();
  const index = idRader.findIndex(row => String(row[0]) === String(id));
  return index < 0 ? 0 : index + 2;
}

function hamtaEllerSkapaAtletregister(spreadsheet) {
  const sheets = [
    ["JumpMeter Atleter", ["Atlet"]],
    ["JumpMeter Grupper", ["Grupp"]],
    ["JumpMeter Atletgrupper", ["Atlet", "Grupp"]]
  ].map(([name, columns]) => {
    const sheet = spreadsheet.getSheetByName(name) || spreadsheet.insertSheet(name);
    if (sheet.getLastRow() === 0) {
      sheet.appendRow(columns);
    } else if (sheet.getRange(1, 1, 1, columns.length).getValues()[0].join("|") !== columns.join("|")) {
      throw new Error(`Rubrikerna i bladet "${name}" stämmer inte med atletregistret.`);
    }
    return sheet;
  });

  return {
    athletesSheet: sheets[0],
    groupsSheet: sheets[1],
    membershipsSheet: sheets[2]
  };
}

function normaliseraAtletnamn(namn) {
  return String(namn || "").trim().toLocaleLowerCase("sv");
}

function hamtaEllerSkapaTestbatteriSheet(spreadsheet) {
  const headers = ["Testbatteri ID", "Namn", "Sekvens (JSON)"];
  const sheet = spreadsheet.getSheetByName("JumpMeter Testbatterier") ||
    spreadsheet.insertSheet("JumpMeter Testbatterier");
  if (sheet.getLastRow() === 0) {
    sheet.appendRow(headers);
  } else if (sheet.getRange(1, 1, 1, headers.length).getValues()[0].join("|") !== headers.join("|")) {
    throw new Error('Rubrikerna i bladet "JumpMeter Testbatterier" stämmer inte.');
  }
  return sheet;
}

function valideraTestbatteriSekvens(sekvens) {
  const tillatnaHopptyper = new Set([
    "normal",
    "left_normal",
    "right_normal",
    "depth",
    "left_depth",
    "right_depth",
    "cmj",
    "squat"
  ]);
  if (!Array.isArray(sekvens) || sekvens.length < 1 || sekvens.length > 20) return null;

  const valideradSekvens = [];
  for (const steg of sekvens) {
    const repetitioner = Number(steg && steg.repetitions);
    if (!steg || !tillatnaHopptyper.has(steg.type) ||
        !Number.isInteger(repetitioner) || repetitioner < 1 || repetitioner > 100) {
      return null;
    }
    valideradSekvens.push({type: steg.type, repetitions: repetitioner});
  }
  return valideradSekvens;
}

function unikaNamn(namnLista) {
  const namnPerNyckel = new Map();
  namnLista.forEach(namn => {
    const rentNamn = String(namn || "").trim();
    const nyckel = normaliseraAtletnamn(rentNamn);
    if (nyckel && !namnPerNyckel.has(nyckel)) namnPerNyckel.set(nyckel, rentNamn);
  });
  return [...namnPerNyckel.values()];
}

function skapaAtletregister(spreadsheet, hoppSheet, vbtSheet) {
  const {athletesSheet, groupsSheet, membershipsSheet} = hamtaEllerSkapaAtletregister(spreadsheet);
  const rosterNames = athletesSheet.getDataRange().getValues().slice(1).map(row => row[0]);
  const jumpNames = hoppSheet.getDataRange().getValues().slice(1).map(row => row[2]);
  const vbtNames = vbtSheet.getDataRange().getValues().slice(1).map(row => row[2]);
  const registeredKeys = new Set(rosterNames.map(normaliseraAtletnamn).filter(Boolean));
  unikaNamn([...jumpNames, ...vbtNames]).forEach(name => {
    if (registeredKeys.has(normaliseraAtletnamn(name))) return;
    athletesSheet.appendRow([name]);
    registeredKeys.add(normaliseraAtletnamn(name));
  });
  const athletes = unikaNamn([...rosterNames, ...jumpNames, ...vbtNames]).sort((a, b) => a.localeCompare(b, "sv"));
  const groups = unikaNamn(groupsSheet.getDataRange().getValues().slice(1).map(row => row[0]))
    .sort((a, b) => a.localeCompare(b, "sv"));
  const groupsByAthlete = new Map();

  membershipsSheet.getDataRange().getValues().slice(1).forEach(row => {
    const athleteKey = normaliseraAtletnamn(row[0]);
    const group = String(row[1] || "").trim();
    if (!athleteKey || !group) return;
    const athleteGroups = groupsByAthlete.get(athleteKey) || [];
    if (!athleteGroups.some(item => normaliseraAtletnamn(item) === normaliseraAtletnamn(group))) {
      athleteGroups.push(group);
    }
    groupsByAthlete.set(athleteKey, athleteGroups);
  });

  return {
    athletes: athletes.map(name => ({
      name,
      groups: groupsByAthlete.get(normaliseraAtletnamn(name)) || []
    })),
    groups,
    athletesSheet,
    groupsSheet,
    membershipsSheet
  };
}

function registreraAtlet(athletesSheet, namn) {
  const athleteKey = normaliseraAtletnamn(namn);
  if (!athleteKey) return "";
  const existing = athletesSheet.getDataRange().getValues().slice(1)
    .map(row => String(row[0] || "").trim())
    .find(item => normaliseraAtletnamn(item) === athleteKey);
  if (existing) return existing;
  athletesSheet.appendRow([String(namn).trim()]);
  return String(namn).trim();
}

function sparaAtletgrupper(membershipsSheet, athlete, groups) {
  const athleteKey = normaliseraAtletnamn(athlete);
  for (let row = membershipsSheet.getLastRow(); row >= 2; row -= 1) {
    if (normaliseraAtletnamn(membershipsSheet.getRange(row, 1).getValue()) === athleteKey) {
      membershipsSheet.deleteRow(row);
    }
  }
  groups.forEach(group => membershipsSheet.appendRow([athlete, group]));
}

function uppdateraAtletnamn(sheet, column, oldName, newName) {
  const lastRow = sheet.getLastRow();
  if (lastRow < 2) return;
  const range = sheet.getRange(2, column, lastRow - 1, 1);
  const values = range.getValues();
  let changed = false;
  values.forEach(row => {
    if (normaliseraAtletnamn(row[0]) === normaliseraAtletnamn(oldName)) {
      row[0] = newName;
      changed = true;
    }
  });
  if (changed) range.setValues(values);
}

function formateraHopphistorikRad(row, tidszon) {
  return {
    id: row[9],
    datum: formateraBladstid(row[0], tidszon, "yyyy-MM-dd"),
    tid: formateraBladstid(row[1], tidszon, "HH:mm:ss"),
    atlet: row[2],
    lage: row[3],
    hojd: row[4],
    lufttid: row[5],
    lufttidKalla: row[8] || (
      String(row[3]).toLowerCase().includes("depth") && row[5] !== "" && row[5] !== null
        ? "uppskattad"
        : ""
    ),
    kontakttid: row[6],
    rsi: row[7]
  };
}

function antalStangbanepunkter(stangbana) {
  try {
    const punkter = JSON.parse(stangbana || "[]");
    return Array.isArray(punkter) ? punkter.length : -1;
  } catch (error) {
    return -1;
  }
}

function formateraVbtHistorikRad(row, tidszon, inkluderaStangbana) {
  const historik = {
    id: row[10],
    datum: formateraBladstid(row[0], tidszon, "yyyy-MM-dd"),
    tid: formateraBladstid(row[1], tidszon, "HH:mm:ss"),
    atlet: row[2],
    ovning: row[3],
    vikt: row[4],
    repetitioner: row[5],
    medelhastighet: row[6],
    topphastighet: row[7],
    effekt: row[8]
  };
  if (inkluderaStangbana) {
    historik.stangbana = row[9] || "[]";
  } else {
    historik.banpunkter = antalStangbanepunkter(row[9]);
  }
  return historik;
}

function grupperaAtletshistorik(data, roster, formateraRad) {
  const namnPerNyckel = new Map(roster.athletes.map(atlet => [
    normaliseraAtletnamn(atlet.name),
    atlet.name
  ]));
  const historikPerAtlet = new Map();
  data.slice(1).forEach(row => {
    const nyckel = normaliseraAtletnamn(row[2]);
    if (!nyckel) return;
    const namn = namnPerNyckel.get(nyckel) || String(row[2]).trim();
    const historik = historikPerAtlet.get(namn) || [];
    historik.push(formateraRad(row));
    historikPerAtlet.set(namn, historik);
  });
  return [...historikPerAtlet].map(([athlete, history]) => ({athlete, history}));
}

function doGet(e) {
  return hanteraBegaran(e);
}

function doPost(e) {
  return hanteraBegaran(e);
}

function hanteraBegaran(e) {
  const params = e.parameter || {};
  const spreadsheet = SpreadsheetApp.getActiveSpreadsheet();
  const sheet = spreadsheet.getSheetByName("Hoppdata") || spreadsheet.insertSheet("Hoppdata");
  const rubriker = ["Datum", "Tid", "Atlet", "Läge", "Höjd (cm)", "Lufttid (s)", "Kontakttid (ms)", "RSI", "Lufttid källa", "Hopp ID"];
  const vbtSheet = spreadsheet.getSheetByName("VBTdata") || spreadsheet.insertSheet("VBTdata");
  const vbtRubriker = ["Datum", "Tid", "Atlet", "Övning", "Vikt (kg)", "Repetitioner", "Medelhastighet (m/s)", "Topphastighet (m/s)", "Effekt (W)", "Stångbana (JSON)", "VBT ID"];

  // Lägg till rubriker om arket är tomt
  if (sheet.getLastRow() === 0) {
    sheet.appendRow(rubriker);
  } else {
    if (sheet.getRange(1, 9).getValue() !== rubriker[8]) {
      sheet.getRange(1, 9).setValue(rubriker[8]);
    }
    if (sheet.getRange(1, 10).getValue() !== rubriker[9]) {
      sheet.getRange(1, 10).setValue(rubriker[9]);
    }
  }

  if (vbtSheet.getLastRow() === 0) {
    vbtSheet.appendRow(vbtRubriker);
  } else {
    vbtRubriker.forEach((rubrik, index) => {
      if (vbtSheet.getRange(1, index + 1).getValue() !== rubrik) {
        vbtSheet.getRange(1, index + 1).setValue(rubrik);
      }
    });
  }

  const lastRow = sheet.getLastRow();
  if (lastRow > 1) {
    const idRader = sheet.getRange(2, 10, lastRow - 1, 1).getValues();
    let harNyaIdn = false;
    idRader.forEach(row => {
      if (!row[0]) {
        row[0] = Utilities.getUuid();
        harNyaIdn = true;
      }
    });
    if (harNyaIdn) sheet.getRange(2, 10, lastRow - 1, 1).setValues(idRader);
  }

  const vbtLastRow = vbtSheet.getLastRow();
  if (vbtLastRow > 1) {
    const idRader = vbtSheet.getRange(2, 11, vbtLastRow - 1, 1).getValues();
    let harNyaIdn = false;
    idRader.forEach(row => {
      if (!row[0]) {
        row[0] = Utilities.getUuid();
        harNyaIdn = true;
      }
    });
    if (harNyaIdn) vbtSheet.getRange(2, 11, vbtLastRow - 1, 1).setValues(idRader);
  }

  const action = params.action;

  if (action === "getTestBatteries") {
    try {
      const batterySheet = hamtaEllerSkapaTestbatteriSheet(spreadsheet);
      const batteries = batterySheet.getDataRange().getValues().slice(1)
        .filter(row => row[0])
        .map(row => {
          const sequence = valideraTestbatteriSekvens(JSON.parse(String(row[2] || "[]")));
          if (!sequence) throw new Error(`Testbatteriet "${row[1]}" har en ogiltig sekvens.`);
          return {id: String(row[0]), name: String(row[1]), sequence};
        });
      return ContentService.createTextOutput(JSON.stringify({batteries})).setMimeType(ContentService.MimeType.JSON);
    } catch (error) {
      return ContentService.createTextOutput(JSON.stringify({
        status: "error",
        error: error.message || "Kunde inte läsa testbatterier"
      })).setMimeType(ContentService.MimeType.JSON);
    }
  }

  if (action === "saveTestBattery") {
    const name = String(params.name || "").trim();
    let sequence;
    try {
      sequence = valideraTestbatteriSekvens(JSON.parse(params.sequence || "null"));
    } catch (error) {
      sequence = null;
    }
    if (!name || name.length > 80 || !sequence) {
      return ContentService.createTextOutput(JSON.stringify({
        status: "error",
        error: "Ange ett namn och en giltig sekvens med 1–20 steg och 1–100 repetitioner per steg."
      })).setMimeType(ContentService.MimeType.JSON);
    }

    const batterySheet = hamtaEllerSkapaTestbatteriSheet(spreadsheet);
    const values = batterySheet.getDataRange().getValues();
    const requestedId = String(params.id || "").trim();
    const existingIndex = requestedId
      ? values.findIndex((row, index) => index > 0 && String(row[0]) === requestedId)
      : -1;
    if (requestedId && existingIndex < 0) {
      return ContentService.createTextOutput(JSON.stringify({
        status: "error",
        error: "Testbatteriet kunde inte hittas."
      })).setMimeType(ContentService.MimeType.JSON);
    }
    const duplicateName = values.slice(1).some((row, index) =>
      normaliseraAtletnamn(row[1]) === normaliseraAtletnamn(name) &&
      index + 1 !== existingIndex
    );
    if (duplicateName) {
      return ContentService.createTextOutput(JSON.stringify({
        status: "error",
        error: "Ett testbatteri med det namnet finns redan."
      })).setMimeType(ContentService.MimeType.JSON);
    }

    const id = requestedId || Utilities.getUuid();
    const savedBattery = {id, name, sequence};
    const row = [id, name, JSON.stringify(sequence)];
    if (existingIndex < 0) {
      batterySheet.appendRow(row);
    } else {
      batterySheet.getRange(existingIndex + 1, 1, 1, row.length).setValues([row]);
    }
    return ContentService.createTextOutput(JSON.stringify({
      status: "success",
      battery: savedBattery
    })).setMimeType(ContentService.MimeType.JSON);
  }

  if (action === "deleteTestBattery") {
    const id = String(params.id || "").trim();
    if (!id) {
      return ContentService.createTextOutput(JSON.stringify({
        status: "error",
        error: "Testbatteriets ID saknas."
      })).setMimeType(ContentService.MimeType.JSON);
    }
    const batterySheet = hamtaEllerSkapaTestbatteriSheet(spreadsheet);
    const values = batterySheet.getDataRange().getValues();
    const rowIndex = values.findIndex((row, index) => index > 0 && String(row[0]) === id);
    if (rowIndex < 0) {
      return ContentService.createTextOutput(JSON.stringify({
        status: "error",
        error: "Testbatteriet kunde inte hittas."
      })).setMimeType(ContentService.MimeType.JSON);
    }
    batterySheet.deleteRow(rowIndex + 1);
    return ContentService.createTextOutput(JSON.stringify({status: "success"})).setMimeType(ContentService.MimeType.JSON);
  }

  // 1. Hämta alla unika atleter (för rullgardinsmenyn)
  if (action === "getAthletes") {
    const roster = skapaAtletregister(spreadsheet, sheet, vbtSheet);
    const athletes = roster.athletes.map(athlete => athlete.name);
    return ContentService.createTextOutput(JSON.stringify(athletes)).setMimeType(ContentService.MimeType.JSON);
  }

  if (action === "getAthleteRoster") {
    const roster = skapaAtletregister(spreadsheet, sheet, vbtSheet);
    return ContentService.createTextOutput(JSON.stringify({
      athletes: roster.athletes,
      groups: roster.groups
    })).setMimeType(ContentService.MimeType.JSON);
  }

  if (action === "addAthlete") {
    const roster = skapaAtletregister(spreadsheet, sheet, vbtSheet);
    const name = String(params.athlete || "").trim();
    if (!name) {
      return ContentService.createTextOutput(JSON.stringify({status: "error", error: "Atletnamn krävs"})).setMimeType(ContentService.MimeType.JSON);
    }
    const athlete = registreraAtlet(roster.athletesSheet, name);
    return ContentService.createTextOutput(JSON.stringify({status: "success", athlete})).setMimeType(ContentService.MimeType.JSON);
  }

  if (action === "addGroup") {
    const roster = skapaAtletregister(spreadsheet, sheet, vbtSheet);
    const name = String(params.group || "").trim();
    if (!name) {
      return ContentService.createTextOutput(JSON.stringify({status: "error", error: "Gruppnamn krävs"})).setMimeType(ContentService.MimeType.JSON);
    }
    const existing = roster.groups.find(group => normaliseraAtletnamn(group) === normaliseraAtletnamn(name));
    if (!existing) roster.groupsSheet.appendRow([name]);
    return ContentService.createTextOutput(JSON.stringify({status: "success", group: existing || name})).setMimeType(ContentService.MimeType.JSON);
  }

  if (action === "updateAthleteGroups") {
    const roster = skapaAtletregister(spreadsheet, sheet, vbtSheet);
    const requestedAthlete = String(params.athlete || "").trim();
    let requestedGroups;
    try {
      requestedGroups = JSON.parse(params.groups || "[]");
    } catch (error) {
      return ContentService.createTextOutput(JSON.stringify({status: "error", error: "Ogiltig grupplista"})).setMimeType(ContentService.MimeType.JSON);
    }
    if (!requestedAthlete || !Array.isArray(requestedGroups) ||
        requestedGroups.some(group => typeof group !== "string")) {
      return ContentService.createTextOutput(JSON.stringify({status: "error", error: "Ogiltig atlet eller grupplista"})).setMimeType(ContentService.MimeType.JSON);
    }
    const athlete = roster.athletes.find(item =>
      normaliseraAtletnamn(item.name) === normaliseraAtletnamn(requestedAthlete)
    );
    if (!athlete) {
      return ContentService.createTextOutput(JSON.stringify({status: "error", error: "Atleten finns inte"})).setMimeType(ContentService.MimeType.JSON);
    }
    const groupsByKey = new Map(roster.groups.map(group => [normaliseraAtletnamn(group), group]));
    const groups = unikaNamn(requestedGroups.map(group => group.trim()))
      .map(group => groupsByKey.get(normaliseraAtletnamn(group)));
    if (groups.some(group => !group)) {
      return ContentService.createTextOutput(JSON.stringify({status: "error", error: "En eller flera grupper finns inte"})).setMimeType(ContentService.MimeType.JSON);
    }
    sparaAtletgrupper(roster.membershipsSheet, athlete.name, groups);
    return ContentService.createTextOutput(JSON.stringify({status: "success", athlete: athlete.name, groups})).setMimeType(ContentService.MimeType.JSON);
  }

  if (action === "updateAthlete") {
    const roster = skapaAtletregister(spreadsheet, sheet, vbtSheet);
    const requestedAthlete = String(params.athlete || "").trim();
    const newName = String(params.newName || "").trim();
    let requestedGroups;
    try {
      requestedGroups = JSON.parse(params.groups || "[]");
    } catch (error) {
      return ContentService.createTextOutput(JSON.stringify({status: "error", error: "Ogiltig grupplista"})).setMimeType(ContentService.MimeType.JSON);
    }
    if (!requestedAthlete || !newName || !Array.isArray(requestedGroups) ||
        requestedGroups.some(group => typeof group !== "string")) {
      return ContentService.createTextOutput(JSON.stringify({status: "error", error: "Ogiltigt atletnamn eller grupplista"})).setMimeType(ContentService.MimeType.JSON);
    }
    const athlete = roster.athletes.find(item =>
      normaliseraAtletnamn(item.name) === normaliseraAtletnamn(requestedAthlete)
    );
    if (!athlete) {
      return ContentService.createTextOutput(JSON.stringify({status: "error", error: "Atleten finns inte"})).setMimeType(ContentService.MimeType.JSON);
    }
    const newNameKey = normaliseraAtletnamn(newName);
    const duplicate = roster.athletes.some(item =>
      normaliseraAtletnamn(item.name) === newNameKey &&
      normaliseraAtletnamn(item.name) !== normaliseraAtletnamn(athlete.name)
    );
    if (duplicate) {
      return ContentService.createTextOutput(JSON.stringify({status: "error", error: "En atlet med det namnet finns redan"})).setMimeType(ContentService.MimeType.JSON);
    }
    const groupsByKey = new Map(roster.groups.map(group => [normaliseraAtletnamn(group), group]));
    const groups = unikaNamn(requestedGroups.map(group => group.trim()))
      .map(group => groupsByKey.get(normaliseraAtletnamn(group)));
    if (groups.some(group => !group)) {
      return ContentService.createTextOutput(JSON.stringify({status: "error", error: "En eller flera grupper finns inte"})).setMimeType(ContentService.MimeType.JSON);
    }

    uppdateraAtletnamn(roster.athletesSheet, 1, athlete.name, newName);
    uppdateraAtletnamn(roster.membershipsSheet, 1, athlete.name, newName);
    uppdateraAtletnamn(sheet, 3, athlete.name, newName);
    uppdateraAtletnamn(vbtSheet, 3, athlete.name, newName);
    sparaAtletgrupper(roster.membershipsSheet, newName, groups);
    return ContentService.createTextOutput(JSON.stringify({status: "success", athlete: newName, groups})).setMimeType(ContentService.MimeType.JSON);
  }

  if (action === "getAllJumpHistory") {
    const roster = skapaAtletregister(spreadsheet, sheet, vbtSheet);
    const history = grupperaAtletshistorik(
      sheet.getDataRange().getValues(),
      roster,
      row => formateraHopphistorikRad(row, spreadsheet.getSpreadsheetTimeZone())
    );
    return ContentService.createTextOutput(JSON.stringify(history)).setMimeType(ContentService.MimeType.JSON);
  }

  if (action === "getAllVbtHistory") {
    const roster = skapaAtletregister(spreadsheet, sheet, vbtSheet);
    const history = grupperaAtletshistorik(
      vbtSheet.getDataRange().getValues(),
      roster,
      row => formateraVbtHistorikRad(row, spreadsheet.getSpreadsheetTimeZone(), false)
    );
    return ContentService.createTextOutput(JSON.stringify(history)).setMimeType(ContentService.MimeType.JSON);
  }

  // 2. Hämta tidigare hopp för en specifik atlet
  if (action === "getHistory") {
    const data = sheet.getDataRange().getValues();
    const history = data.slice(1)
      .filter(row => row[2] === params.athlete)
      .map(row => formateraHopphistorikRad(row, spreadsheet.getSpreadsheetTimeZone()));
    return ContentService.createTextOutput(JSON.stringify(history)).setMimeType(ContentService.MimeType.JSON);
  }

  if (action === "getVbtHistory") {
    const history = vbtSheet.getDataRange().getValues().slice(1)
      .filter(row => row[2] === params.athlete)
      .map(row => formateraVbtHistorikRad(row, spreadsheet.getSpreadsheetTimeZone(), true));
    return ContentService.createTextOutput(JSON.stringify(history)).setMimeType(ContentService.MimeType.JSON);
  }

  // 3. Ändra hopptyp för ett tidigare hopp
  if (action === "updateJumpType") {
    const rowNumber = hittaHoppRad(sheet, params.id);
    if (!rowNumber) {
      return ContentService.createTextOutput(JSON.stringify({status: "error", error: "Hittade inte hoppets ID"})).setMimeType(ContentService.MimeType.JSON);
    }

    const row = sheet.getRange(rowNumber, 1, 1, 8).getValues()[0];
    if (row[2] !== params.atlet) {
      return ContentService.createTextOutput(JSON.stringify({status: "error", error: "Hoppet tillhör inte vald atlet"})).setMimeType(ContentService.MimeType.JSON);
    }

    const typeGroups = {
      "Normal Jump": "flight",
      "Single Leg Jump (left)": "flight",
      "Single Leg Jump (right)": "flight",
      "Counter movement jump": "flight",
      "Squat jump": "flight",
      "Depth Jump": "depth",
      "Single Leg Depth Jump (left)": "depth",
      "Single Leg Depth Jump (right)": "depth"
    };
    const hasFlightData = row[5] !== "" && row[5] !== null;
    const hasDepthData = (row[6] !== "" && row[6] !== null) || (row[7] !== "" && row[7] !== null);
    if (hasFlightData && hasDepthData && typeGroups[row[3]] !== "depth") {
      return ContentService.createTextOutput(JSON.stringify({status: "error", error: "Hoppet innehåller blandade mätdata"})).setMimeType(ContentService.MimeType.JSON);
    }

    const dataGroup = hasDepthData ? "depth"
      : hasFlightData ? "flight"
      : typeGroups[row[3]];
    if (!typeGroups[params.lage] || typeGroups[params.lage] !== dataGroup) {
      return ContentService.createTextOutput(JSON.stringify({status: "error", error: "Hopptypen passar inte hoppets mätdata"})).setMimeType(ContentService.MimeType.JSON);
    }

    sheet.getRange(rowNumber, 4).setValue(params.lage);
    return ContentService.createTextOutput(JSON.stringify({status: "success", lage: params.lage})).setMimeType(ContentService.MimeType.JSON);
  }

  // 4. Ta bort ett hopp efter att ha verifierat att raden fortfarande stämmer
  if (action === "deleteJump") {
    const rowNumber = hittaHoppRad(sheet, params.id);
    if (!rowNumber) {
      return ContentService.createTextOutput(JSON.stringify({status: "error", error: "Hittade inte hoppets ID"})).setMimeType(ContentService.MimeType.JSON);
    }

    const row = sheet.getRange(rowNumber, 1, 1, 3).getValues()[0];
    if (String(row[2]) !== params.atlet) {
      return ContentService.createTextOutput(JSON.stringify({status: "error", error: "Hoppet tillhör inte vald atlet"})).setMimeType(ContentService.MimeType.JSON);
    }

    sheet.deleteRow(rowNumber);
    return ContentService.createTextOutput(JSON.stringify({status: "success"})).setMimeType(ContentService.MimeType.JSON);
  }

  // 5. Spara ett nytt hopp
  if (action === "addJump") {
    const id = Utilities.getUuid();
    sheet.appendRow([
      params.datum,
      params.tid,
      params.atlet,
      params.lage,
      params.hojd,
      params.lufttid,
      params.kontakttid,
      params.rsi,
      params.lufttidKalla,
      id
    ]);
    return ContentService.createTextOutput(JSON.stringify({status: "success", id})).setMimeType(ContentService.MimeType.JSON);
  }

  if (action === "addVbtSet") {
    const numericFields = ["vikt", "repetitioner", "medelhastighet", "topphastighet", "effekt"];
    const values = numericFields.map(field => Number(params[field]));
    if (!params.atlet || !params.ovning || values.some(value => !Number.isFinite(value)) ||
        !Number.isInteger(values[1]) || values[1] < 1) {
      return ContentService.createTextOutput(JSON.stringify({status: "error", error: "Ogiltiga VBT-värden"})).setMimeType(ContentService.MimeType.JSON);
    }

    let stangbana;
    try {
      stangbana = JSON.parse(params.stangbana || "[]");
      if (!Array.isArray(stangbana) || stangbana.some(point =>
        !point || !Number.isFinite(Number(point.t)) || !Number.isFinite(Number(point.position)))) {
        throw new Error("Stångbanan måste vara en lista med punkter som har t och position.");
      }
    } catch (error) {
      return ContentService.createTextOutput(JSON.stringify({status: "error", error: error.message})).setMimeType(ContentService.MimeType.JSON);
    }

    const id = Utilities.getUuid();
    const now = new Date();
    const timezone = spreadsheet.getSpreadsheetTimeZone();
    vbtSheet.appendRow([
      Utilities.formatDate(now, timezone, "yyyy-MM-dd"),
      Utilities.formatDate(now, timezone, "HH:mm:ss"),
      params.atlet,
      params.ovning,
      values[0],
      values[1],
      values[2],
      values[3],
      values[4],
      JSON.stringify(stangbana),
      id
    ]);
    return ContentService.createTextOutput(JSON.stringify({status: "success", id})).setMimeType(ContentService.MimeType.JSON);
  }

  return ContentService.createTextOutput(JSON.stringify({error: "Invalid action"})).setMimeType(ContentService.MimeType.JSON);
}