// ============================================================
//  MODELO: copie para "credenciais.h" e preencha.
//      cp credenciais_exemplo.h credenciais.h
//  O credenciais.h esta no .gitignore e NUNCA deve ir para o git.
// ============================================================
#pragma once

// Usuario completo, com o dominio da instituicao
#define EDUROAM_USUARIO  "seu.usuario@ufca.edu.br"

// Senha do eduroam (normalmente a mesma dos sistemas da universidade)
#define EDUROAM_SENHA    "sua_senha_aqui"

// Identidade externa ("anonima"). Algumas instituicoes pedem
// "anonymous@ufca.edu.br"; na duvida, deixe igual ao usuario.
#define EDUROAM_IDENTIDADE  EDUROAM_USUARIO

// Certificado CA do servidor de autenticacao (opcional, mas mais seguro).
// Peca ao setor de TI o certificado em formato PEM e cole entre as aspas,
// mantendo as quebras de linha com \n. Deixe "" para nao verificar.
#define EDUROAM_CA_PEM  ""
/* Exemplo de formato:
#define EDUROAM_CA_PEM \
  "-----BEGIN CERTIFICATE-----\n" \
  "MIIDxTCCAq2gAwIBAgIQAqx...\n" \
  "-----END CERTIFICATE-----\n"
*/
