// Everyone in the tank. To add a cell, copy a line and change it.
//
//   .name     shown on hover
//   .color    body and arms: { red, green, blue, 255 }

static Cell cells[] = {
	
	/*
	Eduardo
	Marrom escuro
	Come muito pouquinho
	Siesta enorme pq tem preguiça de comer
	Muito ativo quando sem fome
	Pequeno
	Vai devagar com fome
	*/
	{ 
		.name = "Eduardo", 
		.color = { 45, 26, 0, 255 },
		.radius = 10, 
	  	.appetite = {1 , 0}, 
	  	.fullTime = {30, 10},
	  	.speed = 60,
	  	.chase_speed = 40 
	},

	/*
	Renato
	Verde Claro (mas troca de cor)
	Come pouco
	tem um shift
	roda mais rápido que os outros
	*/
	{
	  	.name = "Renato", 
	  	.color = { 0, 230, 60, 255 },
	  	.appetite = { 1, 1 },
		.shift = 3,
		.spin = 0.6
	},
	
	
	/*
	Gabriel
	Azul
	Grandinho
	Adora Siesta
	*/
	{ 
		.name = "Gabriel", 
		.color = { 60, 80, 255, 255 },
	  	.fullTime = { 30, 5 }, 
		.radius = 20,
	},
	
	
	/*
	Dio
	Rubro escuro
	Muito parado depois de comer
	Corre rápido
	*/
	{ 
		.name = "Dio", 
		.color = { 160, 0,  0, 255 }, 
	  	.speed = 10, 
		.chase_speed = 80,
	},


	/*
	Mayumi
	Rosa avermelhado
	Um pouco menor
	Corre muito atrás de comida
	Come pouco toda hora
	*/
	{
		.name = "Mayumi",
		.color = {255, 0, 100, 255},
		.chase_speed = 120,
		.fullTime = {8, 3},
		.appetite = {3, 1},
		.spin = 0.6,
		.chase_spin = 3.5,
		.radius = 13,
	},


	/*
	Sebastião
	Colorido rápido
	pequeno também
	corre super rápido
	fica satisfeito
	*/
	{
		.name = "Sebastiao",
		.color = {120, 100, 200, 255},
		.speed = 20,
		.chase_speed = 130,
		.spin = 0.8,
		.chase_spin = 3.,
		.fullTime = { 50, 10 },
		.appetite = {1, 1},
		.shift = 43,
		.radius = 10,
	},


	/*
	Bruno
	pequeno também
	corre rápido
	*/
	{
		.name = "Bruno",
		.color = {50, 60, 50, 255},
		.speed = 40,
		.chase_speed = 80,
		.spin = 0.5,
		.chase_spin = 2.,
		.radius = 10,
	},


	/*
	Eric
	Verde
	Grande
	Bem Rapido
	*/
	{ 
		.name = "Eric", 
		.color = { 0, 255, 0, 255 },
	  	.fullTime = { 40, 5 },
		.chase_speed = 100,
		.radius = 22,
	},

	
	/*
	Samuel
	Rosado
	Um pouco menor
	tranquilo
	*/

	{
		.name = "Samuel",
		.color = { 255, 176, 210, 255},
		.radius = 13,
	},

	/*
	Fran
	Azul bebê
	um pouco maior
	bem devagar ;)
	*/

	{
		.name = "Fran",
		.color = { 176, 234, 255, 255},
		.speed = 20,
		.chase_speed = 40,
		.spin = 0.2,
	},

	//Daqui em dianta deu preguiça de botar tanta customização
	//mas amo esses amigos tbm ;o

	/*
	Erick
	Azul
	*/

	{
		.name = "Erick",
		.color = { 150, 140, 255, 255},
	},

	/*
	Jodopodro
	Branco
	*/

	{
		.name = "Jodopodro",
		.color = {200, 200, 200, 255}
	},

	/*
	Gabriel
	Cinza claro
	*/

	{
		.name = "DSGab",
		.color = {155, 155, 155, 255}
	},
	/*
	Mauricio
	Marrom Claro
	Gira rápido
	*/

	{
		.name = "Mauricio",
		.color = {210, 85, 0, 255},
		.spin = 2,
	},


};
