# home-UDH1-firmware

> [!IMPORTANT]
> Antes de clonar ou utilizar este repositório, leia obrigatoriamente o repositório [`home-UDH1-guide`](https://github.com/UnipDroidians-Robotics-Team/home-UDH1-guide.git).
>
> O guia contém a estrutura correta do workspace, a configuração do ambiente e as instruções necessárias para trabalhar com a plataforma UDH1.
>
> **Não clone este repositório antes de concluir as instruções apresentadas no guia.**

## Descrição

Este repositório contém o firmware responsável pelo controle do sistema de locomoção do robô UDH1.

O firmware é executado em um Arduino UNO e realiza:

- controle independente das rodas esquerda e direita;
- movimentação para frente, para trás, curvas e giros;
- controle dos drivers ZS-X11H;
- leitura dos encoders;
- envio de dados de odometria pela comunicação serial;
- correção de deslocamento em linha reta;
- parada automática em caso de perda de comunicação.

Este é um repositório privado destinado ao uso interno da equipe UnipDroidians.

## Estrutura do repositório

```text
home-UDH1-firmware/
├── home-UDH1-firmware.ino
├── README.md
└── .gitignore
```

O arquivo `home-UDH1-firmware.ino` deve permanecer diretamente na raiz do repositório e com o mesmo nome da pasta principal.

## Hardware utilizado

- Arduino UNO;
- motores brushless de hoverboard de 36 V;
- rodas de 8 polegadas;
- controladores RioRand ZS-X11H;
- encoders em quadratura;
- bateria de 36 V.

## Requisitos

- Arduino IDE;
- suporte à placa Arduino UNO;
- biblioteca `PinChangeInterrupt`;
- cabo USB compatível com o Arduino UNO.

A biblioteca pode ser instalada pelo Gerenciador de Bibliotecas do Arduino IDE pesquisando por:

```text
PinChangeInterrupt
```

## Pinagem

### Controle dos motores

| Função  | Esquerda | Direita |
| ------- | -------: | ------: |
| Direção |        4 |       7 |
| PWM     |        5 |       9 |
| Freio   |       11 |      13 |

### Encoders

| Função  | Esquerda | Direita |
| ------- | -------: | ------: |
| Canal A |        2 |       3 |
| Canal B |       10 |       6 |

## Comunicação serial

## Comunicação serial

A comunicação serial opera a **115200 baud**.
O mesmo valor deve ser configurado no Arduino IDE e no nó ROS 2 responsável pela comunicação.

### Comando recebido

```text
CMD:cmdEsq;cmdDir
```

Os valores de cada roda devem estar entre `-1.0` e `1.0`.

Exemplo:

```text
CMD:0.5;0.5
```

### Odometria enviada

```text
ODO:pulsosEsq;pulsosDir;dt_ms
```

Exemplo:

```text
ODO:1250;1241;20
```

A integração com os nós e launch files do ROS 2 será documentada depois da análise do repositório `home-UDH1-bringup`.

## Clonagem

> [!WARNING]
> Antes de executar os comandos abaixo, confirme que o `home-UDH1-guide` foi lido e que suas instruções foram concluídas.

Acesse o diretório definido no guia:

```bash
cd ~/UnipDroidian/Home/UDH1/src
```

Clone o repositório:

```bash
git clone https://github.com/UnipDroidians-Robotics-Team/home-UDH1-firmware.git
```

## Compilação e gravação

Abra no Arduino IDE o arquivo:

```text
home-UDH1-firmware/home-UDH1-firmware.ino
```

Depois:

1. conecte o Arduino UNO ao computador;
2. selecione a placa `Arduino Uno`;
3. selecione a porta serial correta;
4. instale a biblioteca `PinChangeInterrupt`;
5. compile o firmware;
6. carregue o código no Arduino.

## Fluxo de desenvolvimento

As alterações devem ser realizadas em uma branch separada.

Não faça alterações diretamente na branch `main`.

### 1. Atualize o repositório

Abra o terminal na pasta do repositório:

```bash
cd ~/UnipDroidian/Home/UDH1/src/home-UDH1-firmware
```

Atualize a branch principal:

```bash
git checkout main
git pull origin main
```

### 2. Crie uma branch

Exemplo:

```bash
git checkout -b fix/adjust-motor-pwm
```

### 3. Edite pelo Arduino IDE

Abra diretamente o arquivo presente no repositório:

```text
home-UDH1-firmware.ino
```

Faça as alterações, salve, compile, grave no Arduino UNO e realize os testes necessários.

Não utilize a opção de salvar uma cópia do arquivo fora da pasta do repositório.

### 4. Verifique as alterações

Depois de salvar o arquivo no Arduino IDE, volte ao terminal:

```bash
git status
git diff
```

Confirme que somente os arquivos esperados foram modificados.

### 5. Faça o commit

Adicione o firmware:

```bash
git add home-UDH1-firmware.ino
```

Faça o commit:

```bash
git commit -m "fix: adjust motor pwm calibration"
```

Caso outros arquivos também tenham sido alterados, adicione somente os arquivos necessários.

Exemplo:

```bash
git add home-UDH1-firmware.ino README.md
git commit -m "docs: update firmware instructions"
```

### 6. Envie a branch

```bash
git push -u origin fix/adjust-motor-pwm
```

Depois, abra um Pull Request para a branch `main`.

O Pull Request deve informar:

- o que foi alterado;
- por que a alteração foi necessária;
- quais testes foram realizados;
- valores anteriores e novos valores, quando houver calibração;
- resultado observado no robô.

### 7. Após o merge

Depois que o Pull Request for revisado e integrado:

```bash
git checkout main
git pull origin main
git branch -d fix/adjust-motor-pwm
```

## Teste básico

Antes de testar:

- mantenha as rodas suspensas;
- confirme as conexões elétricas;
- abra o Monitor Serial;
- selecione `115200 baud`;
- no Monitor Serial, selecione **Nova linha** como final de linha;
- utilize inicialmente comandos de baixa intensidade.

Exemplo:

```text
CMD:0.1;0.1
```

Para interromper o movimento:

```text
CMD:0.0;0.0
```

> [!CAUTION]
> O sistema utiliza motores e alimentação de 36 V.
>
> Desligue a bateria antes de alterar fios, drivers, conectores ou ligações do Arduino.

## Repositórios relacionados

- [`home-UDH1-guide`](https://github.com/UnipDroidians-Robotics-Team/home-UDH1-guide.git)
- [`home-UDH1-bringup`](https://github.com/UnipDroidians-Robotics-Team/home-UDH1-bringup.git)
- [`home-UDH1-navigation`](https://github.com/UnipDroidians-Robotics-Team/home-UDH1-navigation.git)
- [`home-UDH1-teleop`](https://github.com/UnipDroidians-Robotics-Team/home-UDH1-teleop.git)
- [`home-UDH1-description`](https://github.com/UnipDroidians-Robotics-Team/home-UDH1-description.git)
